#!/usr/bin/env python3
"""Empaqueta los sprites de la SD (tools/sdcard/mons/*.bin) en un .pak POR GENERACION
para que el instalador web los suba de un clic: web/sprites-kanto.pak, -johto.pak y
-hoenn.pak, mas web/sprites.json (el indice que lee web/index.html).

Uno por region y no uno solo porque GitHub no admite ficheros de mas de 100 MB y los
386 sprites (normal + shiny) suman mas que eso. Ademas el jugador puede instalar solo
Kanto, o añadir una region despues sin reenviar lo que ya tiene.

thumbs.bin (todas las miniaturas, ~0,4 MB) va en CADA pak: no pertenece a ninguna
region y quien instale solo Johto tambien lo necesita para su galeria. El instalador
se salta los ficheros ya enviados (nombre + tamano), asi que no se manda dos veces.
Los fondos del patio (/yard/NN.bin) no van aqui: son pocos y los pone tools/send_sd.py --yard.

Formato TPAK (little-endian):
  char[4]  "TPAK"
  uint16   count
  count x { uint8 nameLen; char name[nameLen]; uint32 size }   (indice)
  ...datos de cada fichero, en el mismo orden...

El instalador (web/index.html) lo descarga, lo parte por el indice y manda cada
fichero a la placa con el protocolo PUT (igual que tools/send_sd.py).

  uv run tools/pack_bundle.py
"""
import glob
import json
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
MONS = os.path.join(HERE, 'sdcard', 'mons')
WEB = os.path.join(HERE, '..', 'web')

# (id, etiqueta, primer dex, ultimo dex): las fronteras de las generaciones de los juegos
REGIONS = [
    ('kanto', 'Kanto (Gen 1)', 1, 151),
    ('johto', 'Johto (Gen 2)', 152, 251),
    ('hoenn', 'Hoenn (Gen 3)', 252, 386),
]
GITHUB_LIMIT = 100 * 1024 * 1024


def dex_of(path):
    digits = ''.join(c for c in os.path.basename(path) if c.isdigit())
    return int(digits) if digits else 0  # thumbs.bin: 0 = compartido


def write_pak(out, files):
    names = ['mons/' + os.path.basename(f) for f in files]
    blobs = [open(f, 'rb').read() for f in files]
    with open(out, 'wb') as o:
        o.write(b'TPAK')
        o.write(struct.pack('<H', len(files)))
        for name, blob in zip(names, blobs):
            nb = name.encode()
            o.write(struct.pack('<B', len(nb)))
            o.write(nb)
            o.write(struct.pack('<I', len(blob)))
        for blob in blobs:
            o.write(blob)
    return sum(len(b) for b in blobs)


def main():
    files = sorted(glob.glob(os.path.join(MONS, '*.bin')))
    if not files:
        raise SystemExit('no hay sprites en ' + MONS)
    shared = [f for f in files if dex_of(f) == 0]
    index, over = [], False
    for rid, label, lo, hi in REGIONS:
        mine = [f for f in files if lo <= dex_of(f) <= hi]
        if not mine:
            print(f'{rid}: sin sprites empaquetados, se salta')
            continue
        mine = sorted(mine + shared)
        out = os.path.join(WEB, f'sprites-{rid}.pak')
        total = write_pak(out, mine)
        size = os.path.getsize(out)
        flag = ''
        if size > GITHUB_LIMIT:
            flag, over = '  !! SOBRE EL LIMITE DE GITHUB (100 MB)', True
        print(f'{os.path.normpath(out)}: {len(mine)} ficheros, {total / 1048576:.1f} MB datos '
              f'({size / 1048576:.1f} MB total){flag}')
        index.append({'id': rid, 'label': label, 'file': f'sprites-{rid}.pak', 'lo': lo, 'hi': hi,
                      'bytes': size})
    with open(os.path.join(WEB, 'sprites.json'), 'w') as f:
        json.dump({'paks': index}, f, indent=2)
        f.write('\n')
    if over:
        raise SystemExit('un pak pasa de 100 MB: partelo mas (GitHub lo rechazaria)')


if __name__ == '__main__':
    main()
