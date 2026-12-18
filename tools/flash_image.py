#!/usr/bin/env python3
"""The AMOLED-1.75C's sprites: the species set, flashset.h and the FAT image of its "ffat" partition.

The 1.75C has no microSD slot. The files that live on the 2.16's card (/mons/pNNN.bin, /mons/thumbs.bin,
/yard/NN.bin) go into a FAT partition of the internal flash instead (partitions_175c_32MB.csv), which the
firmware mounts with FFat at the same paths. All 386 sprites are 121 MB and the partition holds ~26 MB, so only
the species listed in tools/flash_set.txt go in, and the firmware keeps every other species out of the game
on that board (flashset.h, ANDed into speciesHasArt() in noart.h).

  uv run tools/flash_image.py               # stage the set and build the FAT image; check it fits
  uv run tools/flash_image.py --flash       # ... then write it to the board (esptool, at the partition offset)
  uv run tools/flash_image.py --flash --port /dev/ttyACM0
  uv run tools/flash_image.py --emit        # only regenerate flashset.h from tools/flash_set.txt
  uv run tools/flash_image.py --list        # the set and its sizes; builds nothing

Sources: tools/sdcard/mons/pNNN.bin (tools/pack_pmd.py), tools/sdcard/mons/thumbs.bin (tools/make_thumbs.py),
tools/yard/out/NN-*.bin (tools/pack_yard.py). Shiny sprites (psNNN.bin) stay out: the firmware draws a shiny
with the normal sprite when there is no shiny file. tools/fat_build.py (under PlatformIO's Python, for its
fatfs module) makes the FAT volume from a staging folder in .pio/flashfs/, and this script wraps it in ESP-IDF's
wear-levelling layout (wl_wrap, as ESP-IDF's wl_fatfsgen.py and WL_Flash.cpp lay it out), which FFat mounts.
Not `pio run -t buildfs`: pioarduino's builder reserves a 1-sector WL state, right only for partitions up to
~1 MB; for this one ESP-IDF expects 26-sector states, so its volume would overlap them. Writing the image erases
whatever the partition held (files sent with PUT / tools/send_sd.py); the save (NVS) and the firmware are not
touched.
"""
import argparse
import csv
import glob
import os
import shutil
import struct
import subprocess
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from dex_data import DEX  # noqa: E402

DEX_COUNT = len(DEX)
ENV = 'tamapoke175c'
SET_FILE = os.path.join(ROOT, 'tools', 'flash_set.txt')
HEADER = os.path.join(ROOT, 'flashset.h')
PARTITIONS = os.path.join(ROOT, 'partitions_175c_32MB.csv')
MONS = os.path.join(ROOT, 'tools', 'sdcard', 'mons')
YARD = os.path.join(ROOT, 'tools', 'yard', 'out')
STAGE = os.path.join(ROOT, '.pio', 'flashfs', ENV)
IMAGE = os.path.join(ROOT, '.pio', 'flashfs', ENV + '-ffat.bin')
RAW = os.path.join(ROOT, '.pio', 'flashfs', ENV + '-fat.raw')
PIO_PY = os.path.expanduser('~/.platformio/penv/bin/python')
SECTOR = 4096


def read_set(path=SET_FILE):
    """Dex numbers from flash_set.txt: one number or A-B range per line, # comments."""
    out = set()
    with open(path, encoding='utf-8') as f:
        for n, raw in enumerate(f, 1):
            line = raw.split('#', 1)[0].strip()
            if not line:
                continue
            try:
                if '-' in line:
                    a, b = (int(x) for x in line.split('-', 1))
                else:
                    a = b = int(line)
            except ValueError:
                raise SystemExit('%s:%d: not a dex number or range: %r' % (path, n, raw.strip()))
            if not (1 <= a <= b <= DEX_COUNT):
                raise SystemExit('%s:%d: %r is outside 1..%d' % (path, n, line, DEX_COUNT))
            out.update(range(a, b + 1))
    if not out:
        raise SystemExit('%s: the set is empty' % path)
    return sorted(out)


def bits_for(dexes):
    bits = bytearray((DEX_COUNT + 7) // 8)
    for d in dexes:
        bits[(d - 1) >> 3] |= 1 << ((d - 1) & 7)
    return bytes(bits)


def flashset_bin_bytes(dexes):
    """Binary /mons/flashset.bin loaded at boot by the 1.75C (see flashset_rt.h)."""
    return b'TPFS' + struct.pack('<HH', DEX_COUNT, len(dexes)) + bits_for(dexes)


def format_ranges(dexes):
    """Compact sorted dex numbers into 'A' or 'A-B' lines."""
    if not dexes:
        return []
    out = []
    start = prev = dexes[0]
    for d in dexes[1:]:
        if d == prev + 1:
            prev = d
        else:
            out.append('%d-%d' % (start, prev) if start != prev else '%d' % start)
            start = prev = d
    out.append('%d-%d' % (start, prev) if start != prev else '%d' % start)
    return out


def write_set(dexes, path=SET_FILE):
    """Write dexes as compact ranges to tools/flash_set.txt, keeping its header comments."""
    header = []
    if os.path.isfile(path):
        with open(path, encoding='utf-8') as f:
            for line in f:
                if line.lstrip().startswith('#') or not line.strip():
                    header.append(line.rstrip('\n'))
                else:
                    break
    lines = header + format_ranges(sorted(set(dexes)))
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines) + '\n')


def header_text(dexes):
    bits = bits_for(dexes)
    rows = []
    for i in range(0, len(bits), 16):
        rows.append('  ' + ', '.join('0x%02X' % b for b in bits[i:i + 16]) + ',')
    return ('// GENERATED by tools/flash_image.py --emit from tools/flash_set.txt. Do not edit.\n'
            '//\n'
            '// The species whose sprites fit in the AMOLED-1.75C\'s flash (it has no microSD slot). On that board\n'
            '// (BOARD_AMOLED_175C) noart.h ANDs flashSetHas() into speciesHasArt(), so a species outside the set\n'
            '// never hatches, is never met wild, offered as an evolution or put in a stage. The 2.16 build does not\n'
            '// include this file.\n'
            '#pragma once\n#include <stdint.h>\n\n'
            '#define FLASH_SET_COUNT %d\n'
            '#define FLASH_SET_DEX_COUNT %d  // DEX_COUNT when it was generated (artset.h checks it)\n'
            'static const uint8_t FLASH_SET_BITS[(FLASH_SET_DEX_COUNT + 7) / 8] = {\n%s\n};\n\n'
            '#include "flashset_rt.h"\n') % (len(dexes), DEX_COUNT, '\n'.join(rows))


def emit(dexes):
    with open(HEADER, 'w', encoding='utf-8') as f:
        f.write(header_text(dexes))
    print('wrote %s: %d species' % (os.path.relpath(HEADER, ROOT), len(dexes)))
    print('now rebuild the firmware (pio run -e %s), run the 1.75C host tests (cd test && make run175) '
          'and rebuild the image (uv run tools/flash_image.py)' % ENV)


def partition(name='ffat'):
    """(offset, size) of a partition in partitions_175c_32MB.csv."""
    with open(PARTITIONS, encoding='utf-8') as f:
        for row in csv.reader(line for line in f if line.strip() and not line.lstrip().startswith('#')):
            row = [c.strip() for c in row]
            if row and row[0] == name:
                return int(row[3], 0), int(row[4], 0)
    raise SystemExit('no partition %r in %s' % (name, PARTITIONS))


def wanted_files(dexes):
    """[(source path, path in the image)], and the sprites that are missing."""
    files, missing = [], []
    for d in dexes:
        p = os.path.join(MONS, 'p%03d.bin' % d)
        if os.path.isfile(p):
            files.append((p, 'mons/p%03d.bin' % d))
        else:
            missing.append(d)
    th = os.path.join(MONS, 'thumbs.bin')
    if os.path.isfile(th):
        files.append((th, 'mons/thumbs.bin'))
    else:
        print('warning: no %s (tools/make_thumbs.py): the Pokedex shows numbers' % os.path.relpath(th, ROOT))
    yards = sorted(glob.glob(os.path.join(YARD, '[0-9][0-9]-*.bin')))
    if not yards:
        print('warning: no yard maps in %s (tools/pack_yard.py): the yard draws its plain ground'
              % os.path.relpath(YARD, ROOT))
    for p in yards:
        files.append((p, 'yard/%s.bin' % os.path.basename(p)[:2]))
    return files, missing


def clusters_for(files, cluster):
    return sum((os.path.getsize(p) + cluster - 1) // cluster for p, _ in files)


def stage(files, dexes=None):
    if os.path.isdir(STAGE):
        shutil.rmtree(STAGE)
    for src, dst in files:
        out = os.path.join(STAGE, dst)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        shutil.copyfile(src, out)
    if dexes is not None:
        fs_out = os.path.join(STAGE, 'mons', 'flashset.bin')
        os.makedirs(os.path.dirname(fs_out), exist_ok=True)
        with open(fs_out, 'wb') as f:
            f.write(flashset_bin_bytes(dexes))


def fat_info(img):
    """Read the FAT inside the wear-levelled image: (cluster bytes, total clusters, free clusters)."""
    for base in range(0, min(len(img), 4 * SECTOR), SECTOR):
        bs = img[base:base + 512]
        if len(bs) < 512 or bs[510:512] != b'\x55\xaa':
            continue
        bps = struct.unpack_from('<H', bs, 11)[0]
        if bps != SECTOR:
            continue
        spc, rsv, nfat = bs[13], struct.unpack_from('<H', bs, 14)[0], bs[16]
        nroot = struct.unpack_from('<H', bs, 17)[0]
        tot = struct.unpack_from('<H', bs, 19)[0] or struct.unpack_from('<I', bs, 32)[0]
        fatsz = struct.unpack_from('<H', bs, 22)[0] or struct.unpack_from('<I', bs, 36)[0]
        root_secs = (nroot * 32 + bps - 1) // bps
        data_secs = tot - rsv - nfat * fatsz - root_secs
        n = data_secs // spc
        fat = img[base + rsv * bps: base + (rsv + fatsz) * bps]
        if n < 4085:
            ent = lambda c: (struct.unpack_from('<H', fat, c * 3 // 2)[0] >> (4 * (c & 1))) & 0xFFF  # noqa: E731
        elif n < 65525:
            ent = lambda c: struct.unpack_from('<H', fat, c * 2)[0]  # noqa: E731
        else:
            ent = lambda c: struct.unpack_from('<I', fat, c * 4)[0] & 0x0FFFFFFF  # noqa: E731
        free = sum(1 for c in range(2, n + 2) if ent(c) == 0)
        return spc * bps, n, free
    raise SystemExit('%s: no FAT boot sector found' % IMAGE)


# ESP-IDF wear levelling (components/wear_levelling/WL_Flash.cpp, components/fatfs/wl_fatfsgen.py), with
# CONFIG_WL_SECTOR_SIZE 4096 as in arduino-esp32: [dummy sector][FAT volume][state 1][state 2][config], each
# state big enough for a 64-byte header plus a 16-byte record per partition sector. A fresh state (dummy at 0,
# never moved) maps volume sector i to partition sector i + 1. CRCs: esp_rom_crc32_le(UINT32_MAX, ...), which
# is zlib's crc32 with that start value.
WL_STATE_HEADER = 64
WL_STATE_RECORD = 16
WL_UPDATE_RATE = 16
WL_WR_SIZE = 16
WL_VERSION = 2
WL_TEMP_BUFF = 32


def wl_state_sectors(part_size):
    n = part_size // SECTOR
    return (WL_STATE_HEADER + WL_STATE_RECORD * n + SECTOR - 1) // SECTOR


def wl_fat_sectors(part_size):
    """Sectors the FAT volume gets inside a wear-levelled partition (WL_Flash's flash_size / 4096)."""
    return part_size // SECTOR - 2 * wl_state_sectors(part_size) - 1 - 1


def wl_crc(data):
    return zlib.crc32(data, 0xFFFFFFFF)


def wl_wrap(fat, part_size, device_id=0x7A3A0175):
    nfat = wl_fat_sectors(part_size)
    if len(fat) != nfat * SECTOR:
        raise ValueError('FAT volume is %d bytes, the partition takes %d' % (len(fat), nfat * SECTOR))
    ns = wl_state_sectors(part_size)
    state = struct.pack('<8I', 0, nfat + 1, 0, 0, WL_UPDATE_RATE, SECTOR, WL_VERSION, device_id) + bytes(28)
    state += struct.pack('<I', wl_crc(state))
    state_area = state + b'\xff' * (ns * SECTOR - len(state))
    cfg = struct.pack('<8I', 0, part_size, SECTOR, SECTOR, WL_UPDATE_RATE, WL_WR_SIZE, WL_VERSION, WL_TEMP_BUFF)
    cfg += struct.pack('<I', wl_crc(cfg)) + bytes(12)
    img = b'\xff' * SECTOR + bytes(fat) + state_area + state_area + cfg + b'\xff' * (SECTOR - len(cfg))
    assert len(img) == part_size
    return img


def build(files, dexes=None):
    stage(files, dexes)
    _, size = partition()
    for p in (IMAGE, RAW):
        if os.path.exists(p):
            os.remove(p)
    r = subprocess.run([PIO_PY, os.path.join(ROOT, 'tools', 'fat_build.py'), STAGE, str(wl_fat_sectors(size)), RAW],
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(RAW):
        print((r.stdout + r.stderr)[-3000:])
        raise SystemExit('tools/fat_build.py failed (PlatformIO installed? %s)' % PIO_PY)
    with open(RAW, 'rb') as f:
        img = wl_wrap(f.read(), size)
    os.remove(RAW)
    with open(IMAGE, 'wb') as f:
        f.write(img)
    if len(img) != size:
        raise SystemExit('image is %d bytes, the partition %d' % (len(img), size))
    tot = struct.unpack_from('<H', img, SECTOR + 19)[0] or struct.unpack_from('<I', img, SECTOR + 32)[0]
    if img[SECTOR + 510:SECTOR + 512] != b'\x55\xaa' or tot != wl_fat_sectors(size):
        raise SystemExit('the FAT boot sector is not where wear levelling puts volume sector 0, or not its size')
    cl, total, free = fat_info(img)
    need = clusters_for(files, cl) + (1 if dexes is not None else 0)
    used = total - free
    # every file's clusters (plus the two folders) must be in use: a file the builder dropped would leave them free
    if used < need:
        raise SystemExit('only %d of the %d clusters the files need are in use: files are missing' % (used, need))
    return cl, total, free


def flash(port):
    off, size = partition()
    end = off + size
    base = [PIO_PY, '-m', 'esptool', '--chip', 'esp32s3'] + (['--port', port] if port else [])
    # the image ends at 31.9 MB: on a smaller chip the write would wrap around and overwrite the firmware
    r = subprocess.run(base + ['flash-id'], capture_output=True, text=True)
    out = r.stdout + r.stderr
    sz = None
    for line in out.splitlines():
        if 'flash size' in line.lower() and 'MB' in line:
            try:
                sz = int(line.rsplit(':', 1)[1].strip().upper().replace('MB', '')) * 1024 * 1024
            except ValueError:
                pass
    if r.returncode != 0 or sz is None:
        print(out[-2000:])
        raise SystemExit('esptool flash-id failed: is the board on USB (--port)?')
    if sz < end:
        raise SystemExit('the chip reports %d MB of flash; the ffat partition ends at %.1f MB. '
                         'Not writing (see board_amoled_175c.h / README)' % (sz >> 20, end / 1048576))
    print('flash: %d MB, writing %s at 0x%X ...' % (sz >> 20, os.path.relpath(IMAGE, ROOT), off))
    r = subprocess.run(base + ['--baud', '921600', 'write-flash', '0x%X' % off, IMAGE])
    if r.returncode != 0:
        raise SystemExit('esptool write-flash failed')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--emit', action='store_true', help='only regenerate flashset.h')
    ap.add_argument('--list', action='store_true', help='show the set and sizes, build nothing')
    ap.add_argument('--flash', action='store_true', help='build, then write the image to the board')
    ap.add_argument('--port', help='serial port for --flash (default: esptool picks one)')
    args = ap.parse_args()

    dexes = read_set()
    if args.emit:
        emit(dexes)
        return 0

    # /mons/flashset.bin is bundled in the image and loaded at boot, so custom sets work without rebuilding firmware
    if os.path.isfile(HEADER):
        with open(HEADER, encoding='utf-8') as f:
            if f.read() != header_text(dexes):
                print('note: /mons/flashset.bin overrides compiled-in flashset.h at boot (no firmware rebuild needed)')

    files, missing = wanted_files(dexes)
    off, size = partition()
    total = sum(os.path.getsize(p) for p, _ in files)
    print('set: %d species (%d-%d), %d files, %.1f MB; partition ffat at 0x%X, %.2f MB'
          % (len(dexes), dexes[0], dexes[-1], len(files) + 1, total / 1e6, off, size / 1048576))
    if missing:
        raise SystemExit('missing sprites (tools/pack_pmd.py): %s' % ' '.join(map(str, missing)))
    if args.list:
        return 0

    cl, ncl, free = build(files, dexes)
    print('image: %s, %d bytes; FAT clusters of %d B: %d in use, %d free (%.2f MB free)'
          % (os.path.relpath(IMAGE, ROOT), size, cl, ncl - free, free, free * cl / 1048576))
    if args.flash:
        flash(args.port)
        print('done: reset the board; LS over serial lists the files')
    return 0


if __name__ == '__main__':
    sys.exit(main())
