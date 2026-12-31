#!/usr/bin/env python3
"""A handheld's visible framebuffer frame, as a PNG. Runs on the computer; needs only Python's standard library.

    ssh root@HOST sh -s < fbgrab.sh > frame.fbgz && python3 fb2png.py frame.fbgz screen.png

The input is what fbgrab.sh writes: one line "<width>x<height> <stride> <bits per pixel>", then the frame gzipped,
32-bit BGRA. The alpha byte is dropped: it isn't transparency, and kept it makes a good picture look empty.
"""
import gzip
import struct
import sys
import zlib


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], "rb") as f:
        head = f.readline().decode("ascii", "replace").split()
        body = f.read()
    if len(head) != 3 or "x" not in head[0]:
        sys.exit("fb2png: no frame header: did fbgrab.sh fail?")
    width, height = map(int, head[0].split("x"))
    stride, bpp = int(head[1]), int(head[2])
    if bpp != 32:
        sys.exit(f"fb2png: {bpp} bits per pixel: only 32 is handled")
    data = gzip.decompress(body)
    if len(data) < stride * height:
        sys.exit(f"fb2png: {len(data)} bytes, a {width}x{height} frame needs {stride * height}")
    raw = bytearray()
    for y in range(height):
        line = data[y * stride:y * stride + width * 4]
        row = bytearray(width * 3)
        row[0::3], row[1::3], row[2::3] = line[2::4], line[1::4], line[0::4]
        raw += b"\0" + row

    def chunk(kind, content):
        return struct.pack(">I", len(content)) + kind + content + struct.pack(">I", zlib.crc32(kind + content))

    with open(sys.argv[2], "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b""))
    print(f"{sys.argv[2]}: {width}x{height}")


if __name__ == "__main__":
    main()
