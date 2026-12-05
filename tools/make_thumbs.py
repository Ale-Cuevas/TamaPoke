#!/usr/bin/env python3
"""Genera /mons/thumbs.bin: miniaturas 40x40 de todos los de dex_data (1..DEX_COUNT) para la galeria.

Se derivan del frame frontal (Idle, frame 0) de los sprites PMD ya empaquetados
(tools/sdcard/mons/pNNN.bin, formato TPK2) -> miniaturas legales (CC BY-NC), mismo
estilo que la pantalla principal. Formato TPTH (little-endian):

  char[4] "TPTH"
  uint16  count
  uint32  offset[count]    (desde el inicio del archivo, 1-based: offset[0]=dex 1)
  blobs:  u8 w, u8 h, u8 palCount, u16 pal[palCount], u8 data[w*h] (0xFF transp.)

  uv run tools/make_thumbs.py            # 1..DEX_COUNT
  uv run tools/make_thumbs.py 1-251      # solo hasta ese dex (o A-B)

Una especie sin sprite (noart.h) o con el fichero corrupto se salta: su entrada
queda con offset 0 y el firmware dibuja el numero en esa celda.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from dex_data import DEX  # noqa: E402

DEX_COUNT = len(DEX)

DIR = os.path.join(os.path.dirname(__file__), 'sdcard', 'mons')
CELL = 40


def read_pmd_idle_frame0(path):
    """Frame 0 de la accion Idle (id 0 = vista frontal) de un sprite PMD TPK2."""
    with open(path, 'rb') as f:
        buf = f.read()
    if buf[:4] != b'TPK2':
        raise ValueError('magic TPK2')
    nacts = buf[4]
    (palcount,) = struct.unpack_from('<H', buf, 5)
    pal = list(struct.unpack_from(f'<{palcount}H', buf, 7))
    p = 7 + palcount * 2
    for _ in range(nacts):
        aid, w, h, nf = buf[p], buf[p + 1], buf[p + 2], buf[p + 3]
        p += 4 + nf * 2  # cabecera + ms[]
        if aid == 0:     # PMD_IDLE
            return w, h, pal, buf[p:p + w * h]  # frame 0
        p += w * h * nf
    raise ValueError('sin accion Idle (id 0)')


def shrink(w, h, pal, data):
    # escala a CELL x CELL con vecino mas cercano, conservando aspecto
    scale = min(CELL / w, CELL / h, 1.0)
    nw, nh = max(1, round(w * scale)), max(1, round(h * scale))
    out = bytearray()
    used = {}
    newpal = []
    for y in range(nh):
        sy = min(h - 1, int(y / scale)) if scale < 1 else y
        for x in range(nw):
            sx = min(w - 1, int(x / scale)) if scale < 1 else x
            idx = data[sy * w + sx]
            if idx == 0xFF:
                out.append(0xFF)
                continue
            c = pal[idx]
            if c not in used:
                used[c] = len(newpal)
                newpal.append(c)
            out.append(used[c])
    return nw, nh, newpal, bytes(out)


def main():
    lo, hi = 1, DEX_COUNT
    if len(sys.argv) > 1:
        a = sys.argv[1]
        lo, hi = (map(int, a.split('-', 1)) if '-' in a else (1, int(a)))
        lo, hi = max(1, lo), min(DEX_COUNT, hi)
    blobs = {}
    skipped = []
    for dex in range(lo, hi + 1):
        path = os.path.join(DIR, f'p{dex:03d}.bin')
        try:
            w, h, pal, data = read_pmd_idle_frame0(path)
        except (OSError, ValueError, struct.error):
            skipped.append(dex)
            continue
        nw, nh, npal, ndata = shrink(w, h, pal, data)
        if len(npal) > 255:
            raise ValueError(f'{dex}: paleta {len(npal)}')
        blob = struct.pack('<3B', nw, nh, len(npal))
        blob += struct.pack(f'<{len(npal)}H', *npal)
        blob += ndata
        blobs[dex] = blob

    count = hi
    head = 4 + 2 + 4 * count
    offsets, pos = [], head
    for dex in range(1, count + 1):
        if dex in blobs:
            offsets.append(pos)
            pos += len(blobs[dex])
        else:
            offsets.append(0)   # sin arte: el firmware pone el numero

    out = os.path.join(DIR, 'thumbs.bin')
    with open(out, 'wb') as f:
        f.write(b'TPTH')
        f.write(struct.pack('<H', count))
        f.write(struct.pack(f'<{count}I', *offsets))
        for dex in sorted(blobs):
            f.write(blobs[dex])
    print(f"guardado {out}: {pos / 1024:.0f} KB, {len(blobs)} miniaturas")
    if skipped:
        print(f"sin sprite ({len(skipped)}): {' '.join(map(str, skipped))}")


if __name__ == '__main__':
    main()
