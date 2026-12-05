#!/usr/bin/env python3
"""Empaquetador de sprites PMD (SpriteCollab) para la pantalla principal.

Genera /mons/pNNN.bin (y psNNN.bin shiny) en formato TPK2 multi-accion:

  char[4] "TPK2"
  u8  nActs                          (solo las acciones base, ids 0-11)
  u16 palCount
  u16 pal[palCount]                  (RGB565)
  por accion:
    u8 id, u8 w, u8 h, u8 nFrames
    u16 ms[nFrames]
    u8 data[w*h*nFrames]             (indices, 0xFF transparente)
  acciones extra (ids >= 12): mas registros iguales hasta el final del fichero

Acciones: 0 Idle, 1 WalkL, 2 WalkR, 3 Sleep, 4 Eat, 5 Hurt, 6 Attack,
7 Pose, 8 Hop, 9 Nod, 10 DeepBreath, 11 Sit, 12 WalkUp, 13 WalkDown (las dos
ultimas para el patio visto desde arriba, v2.0). Las que falten se omiten.
Los ids nuevos se anaden siempre al final, nunca se renumeran.

Las extra (ids >= 12) van detras de las nActs contadas: el firmware anterior al
patio (<= v1.68) rechaza el fichero entero si ve un id que no conoce, pero solo
lee nActs registros, asi que ignora la cola. El firmware nuevo lee tambien la
cola hasta el final. La paleta solo crece por el final, asi que los indices de
las acciones base no cambian al anadir acciones.

  uv run tools/pack_pmd.py              # todos (1..DEX_COUNT), normal + shiny
  uv run tools/pack_pmd.py 7 25         # dex concretos
  uv run tools/pack_pmd.py 152-251      # un rango (Johto)
  uv run tools/pack_pmd.py --gen 3      # una generacion (1 Kanto, 2 Johto, 3 Hoenn)
  uv run tools/pack_pmd.py normal 1 4   # solo normales

Los que SpriteCollab no tiene (noart.h, tools/check_sprites.py) fallan limpio y
se listan al final; el firmware ya enseña su numero en su lugar.
"""
import os
import struct
import sys
import urllib.request
import xml.etree.ElementTree as ET
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dex_data import DEX  # noqa: E402  (DEX_COUNT = len(DEX); nunca un literal)

DEX_COUNT = len(DEX)
GENS = {1: (1, 151), 2: (152, 251), 3: (252, 386)}  # fronteras de las regiones de los juegos


def parse_nums(args):
    """Numeros sueltos, rangos 'A-B' y --gen N -> lista de dex (1..DEX_COUNT)."""
    nums = []
    it = iter(args)
    for a in it:
        if a == '--gen':
            lo, hi = GENS[int(next(it))]
            nums += range(lo, min(hi, DEX_COUNT) + 1)
        elif a.isdigit():
            nums.append(int(a))
        elif '-' in a and all(p.isdigit() for p in a.split('-', 1)):
            lo, hi = map(int, a.split('-', 1))
            nums += range(lo, hi + 1)
    nums = [n for n in nums if 1 <= n <= DEX_COUNT]
    return nums or list(range(1, DEX_COUNT + 1))

OUT = os.path.join(os.path.dirname(__file__), 'sdcard', 'mons')
CACHE = os.path.join(os.path.dirname(__file__), 'pmd_cache')
BASE = 'https://raw.githubusercontent.com/PMDCollab/SpriteCollab/master/sprite'
SLOW = 1.4          # el ritmo original de PMD se siente rapido en el tamagotchi
MIN_MS = 70
ALPHA_T = 128

# (id, nombre de accion, fila del sheet) — fila None = 0 si solo hay una
# direcciones del sheet: 0 abajo, 2 DERECHA, 4 arriba, 6 IZQUIERDA (verificado en placa)
# WalkUp/WalkDown: si el sheet no tiene esa fila, la accion se omite (sin caer a la fila 0)
ACTIONS = [
    (0, 'Idle', 0),
    (1, 'Walk', 6),   # izquierda
    (2, 'Walk', 2),   # derecha
    (3, 'Sleep', 0),
    (4, 'Eat', 0),
    (5, 'Hurt', 0),
    (6, 'Attack', 0),
    (7, 'Pose', 0),
    (8, 'Hop', 0),
    (9, 'Nod', 0),
    (10, 'DeepBreath', 0),
    (11, 'Sit', 0),
    (12, 'Walk', 4),  # arriba (de espaldas), patio
    (13, 'Walk', 0),  # abajo (de frente), patio
]
BASE_ACTS = 12      # ids < 12 cuentan en nActs; los demas van en la cola del fichero
STRICT_ROW = {12, 13}


def fetch(url, dest):
    if os.path.exists(dest):
        return True
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    try:
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        data = urllib.request.urlopen(req, timeout=30).read()
        open(dest, 'wb').write(data)
        return True
    except Exception:
        return False


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


def load_animdata(folder):
    path = os.path.join(folder, 'AnimData.xml')
    anims = {}
    tree = ET.parse(path)
    for a in tree.getroot().find('Anims'):
        name = a.find('Name').text
        if a.find('FrameWidth') is None:
            # alias (CopyOf): apunta a otra animacion
            copy = a.find('CopyOf')
            if copy is not None:
                anims[name] = ('copy', copy.text)
            continue
        anims[name] = (int(a.find('FrameWidth').text), int(a.find('FrameHeight').text),
                       [int(d.text) for d in a.find('Durations')], name)
    # resuelve alias (el PNG es el de la animacion original)
    for k, v in list(anims.items()):
        if isinstance(v, tuple) and v[0] == 'copy':
            anims[k] = anims.get(v[1])
    return anims


def pack(dexnum, shiny=False):
    sub = '/0000/0001' if shiny else ''
    folder = os.path.join(CACHE, f'{dexnum:04d}{"s" if shiny else ""}')
    base = f'{BASE}/{dexnum:04d}{sub}'
    if not fetch(f'{base}/AnimData.xml', os.path.join(folder, 'AnimData.xml')):
        raise RuntimeError('sin AnimData.xml')
    anims = load_animdata(folder)

    colmap, pal = {}, []
    packed = []
    for aid, name, row in ACTIONS:
        if name not in anims or anims[name] is None:
            continue
        fw, fh, durs, srcname = anims[name]
        png = os.path.join(folder, f'{srcname}-Anim.png')
        if not fetch(f'{base}/{srcname}-Anim.png', png):
            continue
        im = Image.open(png).convert('RGBA')
        rows = im.size[1] // fh
        if aid in STRICT_ROW and rows <= row:
            continue
        r = row if rows > row else 0
        nf = min(len(durs), im.size[0] // fw, 24)
        data = bytearray()
        for i in range(nf):
            fr = im.crop((i * fw, r * fh, (i + 1) * fw, (r + 1) * fh))
            for px in fr.getdata():
                if px[3] < ALPHA_T:
                    data.append(0xFF)
                    continue
                k = px[:3]
                if k not in colmap:
                    if len(pal) >= 255:
                        # cercano (raro en PMD, paletas cortas)
                        k2 = min(colmap, key=lambda c: sum((a-b)**2 for a, b in zip(c, k)))
                        colmap[k] = colmap[k2]
                    else:
                        colmap[k] = len(pal)
                        pal.append(k)
                data.append(colmap[k])
        ms = [max(MIN_MS, round(d * 1000 / 60 * SLOW)) for d in durs[:nf]]
        packed.append((aid, fw, fh, nf, ms, bytes(data)))

    if not any(p[0] == 0 for p in packed):
        raise RuntimeError('sin Idle')

    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, f'p{"s" if shiny else ""}{dexnum:03d}.bin')
    with open(path, 'wb') as f:
        f.write(b'TPK2')
        packed.sort(key=lambda p: p[0] >= BASE_ACTS)  # estable: base delante, extra en la cola
        f.write(struct.pack('<BH', sum(p[0] < BASE_ACTS for p in packed), len(pal)))
        for r, g, b in pal:
            f.write(struct.pack('<H', rgb565(r, g, b)))
        for aid, fw, fh, nf, ms, data in packed:
            f.write(struct.pack('<4B', aid, fw, fh, nf))
            f.write(struct.pack(f'<{nf}H', *ms))
            f.write(data)
    kb = os.path.getsize(path) / 1024
    print(f"  -> p{'s' if shiny else ''}{dexnum:03d}.bin: {len(packed)} acciones, "
          f"{len(pal)} colores, {kb:.0f} KB")


if __name__ == '__main__':
    args = sys.argv[1:]
    solo_normal = 'normal' in args
    nums = parse_nums(args)
    fallos = []
    for n in nums:
        for sh in ([False] if solo_normal else [False, True]):
            try:
                print(f"#{n:03d}{' shiny' if sh else ''}")
                pack(n, sh)
            except Exception as e:
                print(f"  FALLO: {e}")
                fallos.append((n, sh))
    print(f"FALLOS: {fallos}" if fallos else "TODOS EMPAQUETADOS")
