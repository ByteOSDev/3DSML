#!/usr/bin/env python3
"""Generate a simple original 48x48 3DSML application icon (stdlib only)."""
import struct
import sys
import zlib

W = H = 48
pixels = [[(0, 0, 0, 0) for _ in range(W)] for _ in range(H)]

def put(x, y, color):
    if 0 <= x < W and 0 <= y < H:
        pixels[y][x] = color

def rect(x0, y0, x1, y1, color):
    for y in range(y0, y1):
        for x in range(x0, x1):
            put(x, y, color)

# Rounded purple tile.
purple = (91, 68, 173, 255)
for y in range(2, 46):
    for x in range(2, 46):
        dx = 5 if x < 7 else (42 if x > 41 else x)
        dy = 5 if y < 7 else (42 if y > 41 else y)
        if (x - dx) ** 2 + (y - dy) ** 2 <= 25:
            put(x, y, purple)

# Two stacked display panels, inspired by the 3DS dual-screen layout.
white = (245, 244, 255, 255)
cyan = (111, 218, 235, 255)
rect(11, 9, 37, 27, white)
rect(13, 11, 35, 25, (37, 43, 83, 255))
rect(15, 13, 33, 14, cyan)
rect(15, 16, 29, 17, white)
rect(15, 19, 31, 20, white)
rect(15, 22, 26, 23, cyan)
rect(15, 30, 33, 40, white)
rect(17, 32, 31, 38, (37, 43, 83, 255))
rect(19, 34, 29, 35, cyan)
rect(19, 37, 27, 38, white)

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

raw = b"".join(b"\x00" + bytes(c for px in row for c in px) for row in pixels)
png = b"\x89PNG\r\n\x1a\n"
png += chunk(b"IHDR", struct.pack(">2I5B", W, H, 8, 6, 0, 0, 0))
png += chunk(b"IDAT", zlib.compress(raw, 9))
png += chunk(b"IEND", b"")

out = sys.argv[1] if len(sys.argv) > 1 else "icon.png"
with open(out, "wb") as f:
    f.write(png)
print(f"Generated {out} ({W}x{H})")
