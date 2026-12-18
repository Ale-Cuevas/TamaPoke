#!/usr/bin/env python3
"""Local web UI to pick which Gen 1-3 species go into the AMOLED-1.75C's flash and flash them.

  uv run tools/pick_pets.py                 # open the picker in your browser
  uv run tools/pick_pets.py --no-open       # print the URL without opening a browser
  uv run tools/pick_pets.py --port 8765 --serial /dev/ttyACM0

Saves your selection to tools/flash_set.txt, builds the ffat image (bundling /mons/flashset.bin
so the 1.75C loads your custom set at boot without needing a firmware rebuild), and flashes it
with esptool. Zero third-party Python dependencies.
"""
import argparse
import glob
import http.server
import json
import os
import struct
import subprocess
import sys
import threading
import webbrowser
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from dex_data import DEX, EVO_BRANCHES, SHEDINJA_FROM, TYPE_ACCENTS  # noqa: E402
import flash_image  # noqa: E402

DEX_COUNT = len(DEX)
CLUSTER_BYTES = 8192  # fat_build.py creates 8 KiB clusters on the 25.9 MiB ffat partition
DIR_RESERVE_CLUSTERS = 6  # /mons and /yard directory entries + safety margin
FLASH_LOCK = threading.Lock()


def gen_of(dex):
    if dex <= 151:
        return 1
    if dex <= 251:
        return 2
    return 3


def build_families():
    """Connected components of evolution lines (including branches and Shedinja)."""
    adj = {d: set() for d in range(1, DEX_COUNT + 1)}
    for num, _slug, _disp, _ty, evo, _lvl in DEX:
        if evo and 1 <= evo <= DEX_COUNT:
            adj[num].add(evo)
            adj[evo].add(num)
    for src, targets in EVO_BRANCHES.items():
        for dst in targets:
            if 1 <= src <= DEX_COUNT and 1 <= dst <= DEX_COUNT:
                adj[src].add(dst)
                adj[dst].add(src)
    a, b = SHEDINJA_FROM
    if 1 <= a <= DEX_COUNT and 1 <= b <= DEX_COUNT:
        adj[a].add(b)
        adj[b].add(a)

    seen = set()
    fam_of = {}
    for d in range(1, DEX_COUNT + 1):
        if d in seen:
            continue
        comp = []
        stack = [d]
        seen.add(d)
        while stack:
            cur = stack.pop()
            comp.append(cur)
            for nb in adj[cur]:
                if nb not in seen:
                    seen.add(nb)
                    stack.append(nb)
        comp.sort()
        for x in comp:
            fam_of[x] = comp
    return fam_of


def load_thumbs_index():
    """Parse tools/sdcard/mons/thumbs.bin into {dex: raw_blob}."""
    path = os.path.join(flash_image.MONS, 'thumbs.bin')
    if not os.path.isfile(path):
        return {}
    with open(path, 'rb') as f:
        data = f.read()
    if len(data) < 6 or data[:4] != b'TPTH':
        return {}
    (count,) = struct.unpack_from('<H', data, 4)
    if 6 + 4 * count > len(data):
        return {}
    out = {}
    for d in range(1, count + 1):
        (off,) = struct.unpack_from('<I', data, 6 + 4 * (d - 1))
        if off == 0 or off + 3 > len(data):
            continue
        w, h, pal_n = data[off], data[off + 1], data[off + 2]
        need = 3 + pal_n * 2 + w * h
        if off + need <= len(data):
            out[d] = data[off:off + need]
    return out


def png_chunk(tag, payload):
    return (struct.pack('>I', len(payload)) + tag + payload
            + struct.pack('>I', zlib.crc32(tag + payload) & 0xFFFFFFFF))


def thumb_blob_to_png(blob):
    """Convert one TPTH thumbnail blob (RGB565 palette + indexed pixels) to an RGBA PNG."""
    w, h, pal_n = blob[0], blob[1], blob[2]
    pal_raw = struct.unpack_from('<%dH' % pal_n, blob, 3)
    pal = []
    for c in pal_raw:
        r = ((c >> 11) & 31) * 255 // 31
        g = ((c >> 5) & 63) * 255 // 63
        b = (c & 31) * 255 // 31
        pal.append(bytes((r, g, b, 255)))
    px = blob[3 + pal_n * 2:]
    rows = bytearray()
    trans = b'\x00\x00\x00\x00'
    for y in range(h):
        rows.append(0)  # PNG filter type 0 (None)
        row_off = y * w
        for x in range(w):
            idx = px[row_off + x]
            rows.extend(trans if idx == 0xFF or idx >= pal_n else pal[idx])
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)  # 8-bit RGBA
    return (b'\x89PNG\r\n\x1a\n'
            + png_chunk(b'IHDR', ihdr)
            + png_chunk(b'IDAT', zlib.compress(bytes(rows), 6))
            + png_chunk(b'IEND', b''))


def detect_serial_ports():
    ports = []
    for pat in ('/dev/ttyACM*', '/dev/ttyUSB*', '/dev/cu.usbmodem*', '/dev/cu.usbserial*'):
        ports.extend(sorted(glob.glob(pat)))
    return ports


def compute_budget():
    """Compute exact 8 KiB cluster budget for the 1.75C ffat partition."""
    _, part_size = flash_image.partition()
    fat_secs = flash_image.wl_fat_sectors(part_size)
    # FAT16 on 4096 B sectors with 2 sectors/cluster (8 KiB): 1 reserved + 2*2 FAT + 4 root = 9 metadata sectors
    # (fat_build.py on 6570 sectors yields exactly 3280 clusters of 8192 B)
    spc = CLUSTER_BYTES // flash_image.SECTOR
    total_clusters = (fat_secs - 9) // spc

    fixed_files = []
    th = os.path.join(flash_image.MONS, 'thumbs.bin')
    if os.path.isfile(th):
        fixed_files.append(th)
    fixed_files.extend(sorted(glob.glob(os.path.join(flash_image.YARD, '[0-9][0-9]-*.bin'))))
    fixed_clusters = sum((os.path.getsize(p) + CLUSTER_BYTES - 1) // CLUSTER_BYTES for p in fixed_files)
    fixed_clusters += 1  # /mons/flashset.bin (57 bytes -> 1 cluster)
    fixed_clusters += DIR_RESERVE_CLUSTERS

    avail_clusters = max(0, total_clusters - fixed_clusters)
    return {
        'partBytes': part_size,
        'clusterBytes': CLUSTER_BYTES,
        'totalClusters': total_clusters,
        'fixedClusters': fixed_clusters,
        'availClusters': avail_clusters,
        'availBytes': avail_clusters * CLUSTER_BYTES,
    }


def build_catalog():
    families = build_families()
    items = []
    for num, _slug, disp, ty, _evo, _lvl in DEX:
        p = os.path.join(flash_image.MONS, 'p%03d.bin' % num)
        has_sprite = os.path.isfile(p)
        sz = os.path.getsize(p) if has_sprite else 0
        cl = (sz + CLUSTER_BYTES - 1) // CLUSTER_BYTES if has_sprite else 0
        items.append({
            'dex': num,
            'name': disp.title(),
            'gen': gen_of(num),
            'type': ty,
            'color': TYPE_ACCENTS.get(ty, '#8a8a6a'),
            'bytes': sz,
            'clusters': cl,
            'hasSprite': has_sprite,
            'family': families[num],
        })
    return items


HTML_PAGE = r"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TamaPoke 1.75C · Pet Picker</title>
<style>
  :root {
    --bg: #f2efe1; --card: #ffffff; --ink: #2a2a36; --muted: #6b6b76;
    --accent: #4f93c4; --ok: #4aa85a; --warn: #d48a1f; --bad: #e04a34;
    --border: #d8d2bd; --sel-bg: #eef8f0;
  }
  * { box-sizing: border-box; }
  body { margin: 0; font-family: system-ui, -apple-system, sans-serif; background: var(--bg); color: var(--ink); }
  header {
    position: sticky; top: 0; z-index: 20; background: #faf8f0ee; backdrop-filter: blur(8px);
    border-bottom: 1px solid var(--border); padding: .75rem 1.25rem;
  }
  .head-inner { max-width: 1220px; margin: 0 auto; display: flex; flex-direction: column; gap: .6rem; }
  .top-row { display: flex; align-items: center; justify-content: space-between; gap: 1rem; flex-wrap: wrap; }
  h1 { margin: 0; font-size: 1.25rem; display: flex; align-items: center; gap: .5rem; }
  .sub { font-size: .85rem; color: var(--muted); font-weight: 400; }
  .actions { display: flex; align-items: center; gap: .5rem; flex-wrap: wrap; }
  button, select, input[type=search] {
    font: inherit; font-size: .88rem; border-radius: 9px; border: 1px solid var(--border);
    background: #fff; color: var(--ink); padding: .42rem .75rem;
  }
  button { cursor: pointer; font-weight: 600; transition: background .12s, border-color .12s; }
  button:hover:not(:disabled) { background: var(--bg); border-color: #b5ae97; }
  button:disabled { opacity: .45; cursor: not-allowed; }
  button.primary { background: var(--ok); color: #fff; border-color: #3a8d48; }
  button.primary:hover:not(:disabled) { background: #3f964e; }
  button.accent { background: var(--accent); color: #fff; border-color: #3d7aa8; }
  button.accent:hover:not(:disabled) { background: #3f81b0; }
  .meter-row { display: flex; align-items: center; gap: .9rem; flex-wrap: wrap; }
  .bar-wrap { flex: 1; min-width: 220px; height: 12px; background: #dfd9c5; border-radius: 99px; overflow: hidden; }
  .bar-fill { height: 100%; width: 0%; background: var(--ok); transition: width .15s, background .15s; }
  .bar-fill.warn { background: var(--warn); }
  .bar-fill.bad { background: var(--bad); }
  .stats { font-size: .88rem; font-variant-numeric: tabular-nums; white-space: nowrap; }
  .stats b.bad { color: var(--bad); }
  .controls {
    max-width: 1220px; margin: .85rem auto 0; padding: 0 1.25rem;
    display: flex; align-items: center; justify-content: space-between; gap: .65rem; flex-wrap: wrap;
  }
  .pills { display: flex; gap: .35rem; flex-wrap: wrap; }
  .pill { padding: .35rem .7rem; border-radius: 99px; font-size: .84rem; font-weight: 600; }
  .pill.active { background: var(--ink); color: #fff; border-color: var(--ink); }
  .right-ctrl { display: flex; align-items: center; gap: .5rem; flex-wrap: wrap; }
  label.chk { display: inline-flex; align-items: center; gap: .35rem; font-size: .84rem; color: var(--muted); cursor: pointer; user-select: none; }
  main { max-width: 1220px; margin: .75rem auto 5rem; padding: 0 1.25rem; }
  .grid {
    display: grid; grid-template-columns: repeat(auto-fill, minmax(142px, 1fr)); gap: .55rem;
  }
  .card {
    position: relative; background: var(--card); border: 2px solid var(--border); border-radius: 12px;
    padding: .5rem .5rem .45rem; cursor: pointer; user-select: none;
    display: flex; flex-direction: column; align-items: center; gap: .2rem;
    transition: border-color .1s, background .1s, opacity .1s, transform .08s;
  }
  .card:hover { border-color: #9e967d; transform: translateY(-1px); }
  .card.off { opacity: .55; }
  .card.on { border-color: var(--ok); background: var(--sel-bg); opacity: 1; }
  .card.missing { opacity: .35; cursor: not-allowed; }
  .card .top { width: 100%; display: flex; justify-content: space-between; align-items: center; font-size: .72rem; color: var(--muted); }
  .badge { display: inline-flex; align-items: center; gap: 3px; font-weight: 700; }
  .dot { width: 7px; height: 7px; border-radius: 50%; display: inline-block; }
  .card img { width: 48px; height: 48px; object-fit: contain; image-rendering: pixelated; }
  .card .name { font-size: .84rem; font-weight: 700; text-align: center; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; max-width: 100%; }
  .card .foot { width: 100%; display: flex; justify-content: space-between; align-items: center; font-size: .74rem; color: var(--muted); margin-top: .1rem; }
  .fam-btn {
    font-size: .7rem; font-weight: 600; padding: .1rem .38rem; border-radius: 6px;
    border: 1px solid var(--border); background: #fff; color: var(--ink);
  }
  .fam-btn:hover { background: var(--ink); color: #fff; border-color: var(--ink); }
  .log-panel {
    position: fixed; bottom: 0; left: 0; right: 0; z-index: 30;
    background: #1b1b25; color: #d8dcf0; border-top: 2px solid #353548;
    max-height: 40vh; display: none; flex-direction: column;
  }
  .log-panel.open { display: flex; }
  .log-head {
    display: flex; justify-content: space-between; align-items: center;
    padding: .4rem 1rem; background: #262634; font-size: .84rem;
  }
  .log-head button { padding: .2rem .55rem; font-size: .78rem; background: #36364a; color: #fff; border-color: #4c4c66; }
  #log {
    margin: 0; padding: .7rem 1rem; overflow: auto; font-family: ui-monospace, monospace;
    font-size: .82rem; white-space: pre-wrap; line-height: 1.4;
  }
  .toast {
    position: fixed; right: 1rem; bottom: 1rem; z-index: 40; background: var(--ink); color: #fff;
    padding: .55rem .9rem; border-radius: 10px; font-size: .86rem; opacity: 0; pointer-events: none;
    transition: opacity .2s;
  }
  .toast.show { opacity: 1; }
</style>
</head>
<body>
<header>
  <div class="head-inner">
    <div class="top-row">
      <h1>TamaPoke 1.75C <span class="sub">· Pet Picker (Gen 1–3)</span></h1>
      <div class="actions">
        <select id="serialPort" title="Serial port for flashing"></select>
        <label class="chk" title="Only needed once if your 1.75C firmware predates runtime /mons/flashset.bin support">
          <input type="checkbox" id="alsoFw"> Flash firmware too
        </label>
        <button id="btnSave">Save list</button>
        <button id="btnBuild" class="accent">Build image</button>
        <button id="btnFlash" class="primary">Flash to 1.75C</button>
      </div>
    </div>
    <div class="meter-row">
      <div class="bar-wrap"><div class="bar-fill" id="barFill"></div></div>
      <div class="stats" id="stats">Loading…</div>
    </div>
  </div>
</header>

<div class="controls">
  <div class="pills" id="genPills">
    <button class="pill active" data-filter="all">All (386)</button>
    <button class="pill" data-filter="1">Gen 1 (151)</button>
    <button class="pill" data-filter="2">Gen 2 (100)</button>
    <button class="pill" data-filter="3">Gen 3 (135)</button>
    <button class="pill" data-filter="sel">Selected</button>
  </div>
  <div class="right-ctrl">
    <input type="search" id="search" placeholder="Search name or #…" autocomplete="off">
    <label class="chk" title="Clicking a card toggles its whole evolution line">
      <input type="checkbox" id="famMode" checked> Toggle whole evo line
    </label>
    <select id="preset">
      <option value="">Presets…</option>
      <option value="gen1">Gen 1 (Kanto · 151)</option>
      <option value="gen2">Gen 2 (Johto · 100)</option>
      <option value="gen3">Gen 3 (Hoenn · 135)</option>
      <option value="starters">All 9 starter lines (27)</option>
      <option value="saved">Revert to flash_set.txt</option>
      <option value="clear">Clear all</option>
    </select>
  </div>
</div>

<main>
  <div class="grid" id="grid"></div>
</main>

<div class="log-panel" id="logPanel">
  <div class="log-head">
    <span id="logTitle">Output</span>
    <button id="btnCloseLog">Close</button>
  </div>
  <pre id="log"></pre>
</div>
<div class="toast" id="toast"></div>

<script>
let DATA = null;
let selected = new Set();
let savedSet = new Set();
let filter = 'all';
let busy = false;
const cardMap = new Map();

const $ = (id) => document.getElementById(id);
const fmtMiB = (b) => (b / 1048576).toFixed(2);
const fmtKiB = (b) => Math.round(b / 1024) + ' KB';

function toast(msg) {
  const el = $('toast');
  el.textContent = msg;
  el.classList.add('show');
  clearTimeout(toast._t);
  toast._t = setTimeout(() => el.classList.remove('show'), 2600);
}

function usage() {
  let cl = 0;
  for (const s of DATA.species) if (selected.has(s.dex)) cl += s.clusters;
  const avail = DATA.budget.availClusters;
  const cb = DATA.budget.clusterBytes;
  return { cl, avail, usedBytes: cl * cb, availBytes: avail * cb, freeBytes: (avail - cl) * cb, over: cl > avail };
}

function updateStats() {
  const u = usage();
  const pct = u.avail ? Math.min(100, (u.cl / u.avail) * 100) : 100;
  const fill = $('barFill');
  fill.style.width = pct.toFixed(1) + '%';
  fill.classList.toggle('bad', u.over);
  fill.classList.toggle('warn', !u.over && pct >= 92);

  const freeTxt = u.over
    ? `<b class="bad">over by ${fmtMiB(-u.freeBytes)} MiB</b>`
    : `${fmtMiB(u.freeBytes)} MiB free`;
  $('stats').innerHTML = `<b>${selected.size}</b> pets · <b>${fmtMiB(u.usedBytes)}</b> / ${fmtMiB(u.availBytes)} MiB (${freeTxt})`;

  const invalid = busy || selected.size === 0 || u.over;
  $('btnSave').disabled = invalid;
  $('btnBuild').disabled = invalid;
  $('btnFlash').disabled = invalid;

  const selPill = document.querySelector('.pill[data-filter="sel"]');
  if (selPill) selPill.textContent = `Selected (${selected.size})`;
}

function syncCard(dex) {
  const el = cardMap.get(dex);
  if (!el) return;
  const on = selected.has(dex);
  el.classList.toggle('on', on);
  el.classList.toggle('off', !on);
}

function toggleOne(s) {
  if (!s.hasSprite) return;
  if (selected.has(s.dex)) selected.delete(s.dex);
  else selected.add(s.dex);
  syncCard(s.dex);
  updateStats();
  if (filter === 'sel') applyFilter();
}

function toggleFamily(s) {
  const members = s.family.map(d => DATA.species[d - 1]).filter(x => x && x.hasSprite);
  const allOn = members.every(x => selected.has(x.dex));
  for (const m of members) {
    if (allOn) selected.delete(m.dex);
    else selected.add(m.dex);
    syncCard(m.dex);
  }
  updateStats();
  if (filter === 'sel') applyFilter();
}

function renderGrid() {
  const grid = $('grid');
  grid.innerHTML = '';
  cardMap.clear();
  const frag = document.createDocumentFragment();
  for (const s of DATA.species) {
    const card = document.createElement('div');
    card.className = 'card ' + (s.hasSprite ? (selected.has(s.dex) ? 'on' : 'off') : 'missing');
    card.dataset.dex = s.dex;
    const famBtn = s.family.length > 1
      ? `<button type="button" class="fam-btn" title="Toggle entire evolution line (${s.family.length})">line ×${s.family.length}</button>`
      : '';
    card.innerHTML = `
      <div class="top">
        <span class="badge"><span class="dot" style="background:${s.color}"></span>#${String(s.dex).padStart(3, '0')}</span>
        <span>G${s.gen}</span>
      </div>
      <img src="/thumb/${s.dex}.png" alt="${s.name}" loading="lazy">
      <div class="name" title="${s.name}">${s.name}</div>
      <div class="foot"><span>${s.hasSprite ? fmtKiB(s.clusters * DATA.budget.clusterBytes) : 'no art'}</span>${famBtn}</div>`;
    card.addEventListener('click', (ev) => {
      if (ev.target.closest('.fam-btn')) {
        ev.stopPropagation();
        toggleFamily(s);
        return;
      }
      if ($('famMode').checked && s.family.length > 1) toggleFamily(s);
      else toggleOne(s);
    });
    cardMap.set(s.dex, card);
    frag.appendChild(card);
  }
  grid.appendChild(frag);
}

function applyFilter() {
  const q = $('search').value.trim().toLowerCase();
  for (const s of DATA.species) {
    const el = cardMap.get(s.dex);
    let show = true;
    if (filter === 'sel') show = selected.has(s.dex);
    else if (filter !== 'all') show = String(s.gen) === filter;
    if (show && q) {
      const num = String(s.dex);
      const pad = num.padStart(3, '0');
      show = s.name.toLowerCase().includes(q) || num.includes(q) || pad.includes(q);
    }
    el.style.display = show ? '' : 'none';
  }
}

function setSelection(dexes) {
  selected = new Set(dexes.filter(d => DATA.species[d - 1] && DATA.species[d - 1].hasSprite));
  for (const s of DATA.species) syncCard(s.dex);
  updateStats();
  applyFilter();
}

async function runStream(url, body, title) {
  busy = true;
  updateStats();
  $('logPanel').classList.add('open');
  $('logTitle').textContent = title + '…';
  $('log').textContent = '';
  try {
    const res = await fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(body),
    });
    const reader = res.body.getReader();
    const dec = new TextDecoder();
    while (true) {
      const { value, done } = await reader.read();
      if (done) break;
      $('log').textContent += dec.decode(value, { stream: true });
      $('log').scrollTop = $('log').scrollHeight;
    }
    $('logTitle').textContent = title + (res.ok ? ' — done' : ' — failed');
    if (res.ok) savedSet = new Set(selected);
  } catch (err) {
    $('log').textContent += '\nError: ' + err.message + '\n';
    $('logTitle').textContent = title + ' — error';
  } finally {
    busy = false;
    updateStats();
  }
}

async function init() {
  const res = await fetch('/api/data');
  DATA = await res.json();
  selected = new Set(DATA.selected);
  savedSet = new Set(DATA.selected);

  const sel = $('serialPort');
  sel.innerHTML = '<option value="">Auto serial port</option>';
  for (const p of DATA.ports) {
    const opt = document.createElement('option');
    opt.value = p;
    opt.textContent = p;
    if (p === DATA.defaultSerial) opt.selected = true;
    sel.appendChild(opt);
  }
  if (DATA.defaultSerial && !DATA.ports.includes(DATA.defaultSerial)) {
    const opt = document.createElement('option');
    opt.value = DATA.defaultSerial;
    opt.textContent = DATA.defaultSerial;
    opt.selected = true;
    sel.appendChild(opt);
  }

  renderGrid();
  updateStats();
  applyFilter();
}

$('genPills').addEventListener('click', (ev) => {
  const btn = ev.target.closest('.pill');
  if (!btn) return;
  document.querySelectorAll('.pill').forEach(p => p.classList.remove('active'));
  btn.classList.add('active');
  filter = btn.dataset.filter;
  applyFilter();
});

$('search').addEventListener('input', applyFilter);

$('preset').addEventListener('change', () => {
  const v = $('preset').value;
  $('preset').value = '';
  if (!v) return;
  if (v === 'gen1') setSelection(DATA.species.filter(s => s.gen === 1).map(s => s.dex));
  else if (v === 'gen2') setSelection(DATA.species.filter(s => s.gen === 2).map(s => s.dex));
  else if (v === 'gen3') setSelection(DATA.species.filter(s => s.gen === 3).map(s => s.dex));
  else if (v === 'starters') {
    const bases = [1, 4, 7, 152, 155, 158, 252, 255, 258];
    const out = [];
    for (const b of bases) out.push(...DATA.species[b - 1].family);
    setSelection(out);
  }
  else if (v === 'saved') setSelection([...savedSet]);
  else if (v === 'clear') setSelection([]);
});

$('btnSave').addEventListener('click', async () => {
  const res = await fetch('/api/save', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ dexes: [...selected].sort((a, b) => a - b) }),
  });
  const j = await res.json();
  if (res.ok && j.ok) {
    savedSet = new Set(selected);
    toast(`Saved ${j.count} pets to tools/flash_set.txt`);
  } else {
    toast('Save failed: ' + (j.error || res.status));
  }
});

$('btnBuild').addEventListener('click', () => {
  runStream('/api/build', { dexes: [...selected].sort((a, b) => a - b) }, 'Build ffat image');
});

$('btnFlash').addEventListener('click', () => {
  runStream('/api/flash', {
    dexes: [...selected].sort((a, b) => a - b),
    serialPort: $('serialPort').value,
    flashFirmware: $('alsoFw').checked,
  }, 'Flash to 1.75C');
});

$('btnCloseLog').addEventListener('click', () => $('logPanel').classList.remove('open'));

init();
</script>
</body>
</html>
"""


class PickerState:
    def __init__(self, default_serial=''):
        self.default_serial = default_serial
        self.catalog = build_catalog()
        self.budget = compute_budget()
        self.thumbs = load_thumbs_index()
        self.png_cache = {}

    def get_thumb_png(self, dex):
        if dex in self.png_cache:
            return self.png_cache[dex]
        blob = self.thumbs.get(dex)
        if not blob:
            return None
        png = thumb_blob_to_png(blob)
        self.png_cache[dex] = png
        return png

    def validate_dexes(self, raw_dexes):
        if not isinstance(raw_dexes, list) or not raw_dexes:
            return None, 'selection is empty'
        try:
            dexes = sorted({int(d) for d in raw_dexes})
        except (TypeError, ValueError):
            return None, 'invalid dex numbers'
        if dexes[0] < 1 or dexes[-1] > DEX_COUNT:
            return None, 'dex number out of range 1..%d' % DEX_COUNT
        missing = [d for d in dexes if not self.catalog[d - 1]['hasSprite']]
        if missing:
            return None, 'missing sprites for: %s' % ', '.join(map(str, missing[:10]))
        used_cl = sum(self.catalog[d - 1]['clusters'] for d in dexes)
        if used_cl > self.budget['availClusters']:
            return None, 'selection exceeds ffat budget (%d > %d clusters)' % (used_cl, self.budget['availClusters'])
        return dexes, None


def make_handler(state):
    class Handler(http.server.BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            pass  # keep terminal clean

        def send_json(self, code, obj):
            body = json.dumps(obj).encode('utf-8')
            self.send_response(code)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def read_json(self):
            n = int(self.headers.get('Content-Length', '0'))
            raw = self.rfile.read(n) if n > 0 else b'{}'
            return json.loads(raw.decode('utf-8'))

        def do_GET(self):
            if self.path in ('/', '/index.html'):
                body = HTML_PAGE.encode('utf-8')
                self.send_response(200)
                self.send_header('Content-Type', 'text/html; charset=utf-8')
                self.send_header('Content-Length', str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return

            if self.path == '/api/data':
                try:
                    cur = flash_image.read_set()
                except SystemExit:
                    cur = list(range(1, 152))
                self.send_json(200, {
                    'budget': state.budget,
                    'selected': cur,
                    'species': state.catalog,
                    'ports': detect_serial_ports(),
                    'defaultSerial': state.default_serial,
                })
                return

            if self.path.startswith('/thumb/') and self.path.endswith('.png'):
                try:
                    dex = int(self.path[len('/thumb/'):-len('.png')])
                except ValueError:
                    self.send_error(404)
                    return
                png = state.get_thumb_png(dex)
                if not png:
                    self.send_error(404)
                    return
                self.send_response(200)
                self.send_header('Content-Type', 'image/png')
                self.send_header('Cache-Control', 'public, max-age=86400')
                self.send_header('Content-Length', str(len(png)))
                self.end_headers()
                self.wfile.write(png)
                return

            self.send_error(404)

        def stream_commands(self, cmds):
            if not FLASH_LOCK.acquire(blocking=False):
                self.send_response(409)
                self.send_header('Content-Type', 'text/plain; charset=utf-8')
                self.end_headers()
                self.wfile.write(b'Another build/flash operation is already running.\n')
                return
            try:
                self.send_response(200)
                self.send_header('Content-Type', 'text/plain; charset=utf-8')
                self.send_header('Cache-Control', 'no-cache')
                self.end_headers()
                for label, cmd in cmds:
                    self.wfile.write(('$ %s\n' % label).encode('utf-8'))
                    self.wfile.flush()
                    proc = subprocess.Popen(
                        cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                        text=True, bufsize=1,
                    )
                    for line in proc.stdout:
                        self.wfile.write(line.encode('utf-8', errors='replace'))
                        self.wfile.flush()
                    rc = proc.wait()
                    if rc != 0:
                        self.wfile.write(('\n[FAILED: exit code %d]\n' % rc).encode('utf-8'))
                        self.wfile.flush()
                        return
                self.wfile.write(b'\n[ALL DONE]\n')
                self.wfile.flush()
            finally:
                FLASH_LOCK.release()

        def do_POST(self):
            try:
                body = self.read_json()
            except Exception as e:
                self.send_json(400, {'ok': False, 'error': str(e)})
                return

            dexes, err = state.validate_dexes(body.get('dexes'))
            if err:
                self.send_json(400, {'ok': False, 'error': err})
                return

            flash_image.write_set(dexes)

            if self.path == '/api/save':
                self.send_json(200, {
                    'ok': True,
                    'count': len(dexes),
                    'ranges': flash_image.format_ranges(dexes),
                })
                return

            if self.path == '/api/build':
                cmd = [sys.executable, os.path.join(ROOT, 'tools', 'flash_image.py')]
                self.stream_commands([('tools/flash_image.py', cmd)])
                return

            if self.path == '/api/flash':
                port = (body.get('serialPort') or '').strip()
                cmds = []
                if body.get('flashFirmware'):
                    fw_cmd = ['pio', 'run', '-e', flash_image.ENV, '-t', 'upload']
                    if port:
                        fw_cmd += ['--upload-port', port]
                    cmds.append((' '.join(fw_cmd), fw_cmd))
                img_cmd = [sys.executable, os.path.join(ROOT, 'tools', 'flash_image.py'), '--flash']
                if port:
                    img_cmd += ['--port', port]
                cmds.append(('tools/flash_image.py --flash' + (' --port ' + port if port else ''), img_cmd))
                self.stream_commands(cmds)
                return

            self.send_error(404)

    return Handler


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--port', type=int, default=8765, help='local HTTP port (default 8765)')
    ap.add_argument('--serial', default='', help='default serial port for flashing (e.g. /dev/ttyACM0)')
    ap.add_argument('--no-open', action='store_true', help='do not auto-open the browser')
    args = ap.parse_args()

    state = PickerState(default_serial=args.serial)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', args.port), make_handler(state))
    url = 'http://127.0.0.1:%d/' % srv.server_address[1]
    print('TamaPoke 1.75C Pet Picker listening on %s (Ctrl-C to stop)' % url, flush=True)
    if not args.no_open:
        threading.Timer(0.25, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print('\nstopped.')
    finally:
        srv.server_close()
    return 0


if __name__ == '__main__':
    sys.exit(main())
