#!/usr/bin/env python3
"""Build a plain FAT volume from a folder, for tools/flash_image.py (which adds the wear-levelling layer).

Runs under PlatformIO's Python, which carries the `fatfs` (fatfs-ng) module:

  ~/.platformio/penv/bin/python tools/fat_build.py <folder> <sectors> <out.bin>

Same mkfs settings as pioarduino's FAT builder (4096-byte sectors, 2 FATs, 512 root entries, automatic cluster
size), but the volume size is given by the caller: pioarduino's builder sizes the volume for a 1-sector
wear-levelling state, which only matches ESP-IDF for partitions up to ~1 MB. Every file is read back and
compared after the volume is written; any difference or a file that did not fit is an error (exit 1).
"""
import os
import sys

from fatfs import Partition, PartitionExtended, RamDisk
from fatfs.wrapper import PY_FR_OK as FR_OK
from fatfs.wrapper import pyf_mkfs

SECTOR = 4096


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    src, sectors, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
    storage = bytearray(sectors * SECTOR)
    disk = RamDisk(storage, sector_size=SECTOR, sector_count=sectors)
    base = Partition(disk)
    if pyf_mkfs(base.pname, n_fat=2, align=0, n_root=512, au_size=0, workarea_size=SECTOR * 2) != FR_OK:
        raise SystemExit('mkfs failed')
    base.mount()
    part = PartitionExtended(base)
    files = []
    for root, dirs, names in os.walk(src):
        dirs.sort()
        rel = os.path.relpath(root, src)
        if rel != '.':
            part.mkdir('/' + rel.replace(os.sep, '/'))
        for n in sorted(names):
            path = os.path.join(root, n)
            fs = '/' + os.path.relpath(path, src).replace(os.sep, '/')
            with open(path, 'rb') as f:
                data = f.read()
            try:
                with part.open(fs, 'w') as d:
                    d.write(data)
            except Exception as e:  # the volume is full
                raise SystemExit('%s does not fit: %s' % (fs, e))
            files.append((fs, data))
    base.unmount()
    # read everything back from a fresh mount
    base = Partition(RamDisk(storage, sector_size=SECTOR, sector_count=sectors))
    base.mount()
    part = PartitionExtended(base)
    for fs, data in files:
        if bytes(part.read_file(fs)) != data:
            raise SystemExit('%s reads back different' % fs)
    base.unmount()
    with open(out, 'wb') as f:
        f.write(storage)
    print('fat_build: %d files in %d sectors, read back OK' % (len(files), sectors))


if __name__ == '__main__':
    main()
