#!/usr/bin/env python3
"""Packs PNG files into one Windows .ico, each PNG an image of its own size (Windows Vista and later read PNG entries).

Usage: make_ico.py OUT.ico IN.png...   The build renders the PNGs from assets/logo/ with rsvg-convert (cmake/Icon.cmake).
       make_ico.py --check ICO SIZE...  Fails unless ICO holds exactly these sizes, each a PNG (a ctest).
"""

import pathlib
import struct
import sys


def main(out: str, pngs: list[str]) -> None:
    images = [pathlib.Path(p).read_bytes() for p in pngs]
    entries, offset = [], 6 + 16 * len(images)
    for p, data in zip(pngs, images):
        if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
            sys.exit(f"{p}: not a PNG")
        w, h = struct.unpack(">II", data[16:24])
        if not (0 < w <= 256 and 0 < h <= 256):
            sys.exit(f"{p}: {w}x{h}, an icon image is 1 to 256 px")
        # ICONDIRENTRY: width, height (0 means 256), colors, reserved, planes, bits per pixel, size, offset.
        entries.append(struct.pack("<BBBBHHII", w % 256, h % 256, 0, 0, 1, 32, len(data), offset))
        offset += len(data)
    with open(out, "wb") as f:
        f.write(struct.pack("<HHH", 0, 1, len(images)))  # ICONDIR: reserved, type 1 = icon, count
        f.write(b"".join(entries) + b"".join(images))


def check(ico: str, sizes: list[int]) -> None:
    data = pathlib.Path(ico).read_bytes()
    count = struct.unpack("<HHH", data[:6])[2]
    found = []
    for i in range(count):
        w, *_, size, offset = struct.unpack("<BBBBHHII", data[6 + 16 * i : 22 + 16 * i])
        if data[offset : offset + 8] != b"\x89PNG\r\n\x1a\n" or offset + size > len(data):
            sys.exit(f"{ico}: image {i} is not a whole PNG")
        found.append(w or 256)
    if found != sizes:
        sys.exit(f"{ico}: sizes {found}, expected {sizes}")
    print(f"{ico}: {found}")


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    if sys.argv[1] == "--check":
        check(sys.argv[2], [int(s) for s in sys.argv[3:]])
    else:
        main(sys.argv[1], sys.argv[2:])
