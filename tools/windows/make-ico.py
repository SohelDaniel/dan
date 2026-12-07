#!/usr/bin/env python3
"""app/dan.ico, the icon Windows shows for Dan.exe, from app/icon.png (the picture the Mac's icon is cut from).

    python3 tools/windows/make-ico.py        on a Mac: the sizes are made by sips. Commit the result.

An .ico holds one picture for each size Windows asks for. The small ones are plain bitmaps, which everything that
reads an icon understands; 256 is a PNG, as Windows itself writes it.
"""
import os, struct, subprocess, sys, tempfile, zlib

HERE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SIZES = [16, 20, 24, 32, 40, 48, 64, 256]


def pixels(png):
    """Rows of RGBA bytes, top to bottom, from an 8-bit RGBA PNG that is not interlaced (what sips writes)."""
    assert png[:8] == b'\x89PNG\r\n\x1a\n', 'not a PNG'
    at, data, head = 8, b'', None
    while at < len(png):
        size, kind = struct.unpack('>I4s', png[at:at + 8])
        body = png[at + 8:at + 8 + size]
        if kind == b'IHDR': head = struct.unpack('>IIBBBBB', body)
        if kind == b'IDAT': data += body
        at += 12 + size
    wide, high, depth, colour, _, _, interlaced = head
    assert (depth, colour, interlaced) == (8, 6, 0), 'expected 8-bit RGBA, not interlaced: %r' % (head,)
    raw, step, rows, before = zlib.decompress(data), wide * 4, [], bytearray(wide * 4)
    for y in range(high):
        kind, line = raw[y * (step + 1)], bytearray(raw[y * (step + 1) + 1:(y + 1) * (step + 1)])
        for i in range(step):  # the five ways a PNG line is written from its neighbours
            left, up, corner = (line[i - 4] if i >= 4 else 0), before[i], (before[i - 4] if i >= 4 else 0)
            if kind == 1: line[i] = (line[i] + left) & 255
            elif kind == 2: line[i] = (line[i] + up) & 255
            elif kind == 3: line[i] = (line[i] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - corner
                a, b, c = abs(p - left), abs(p - up), abs(p - corner)
                line[i] = (line[i] + (left if a <= b and a <= c else up if b <= c else corner)) & 255
        rows.append(bytes(line)); before = line
    return wide, high, rows


def bitmap(png):
    """An icon's picture as a bitmap: the header, the pixels bottom to top as BGRA, then a mask of what is clear."""
    wide, high, rows = pixels(png)
    colour, mask = b'', b''
    for row in reversed(rows):
        colour += b''.join(bytes((row[i + 2], row[i + 1], row[i], row[i + 3])) for i in range(0, wide * 4, 4))
        bits = bytearray((wide + 31) // 32 * 4)
        for x in range(wide):
            if row[x * 4 + 3] == 0: bits[x // 8] |= 0x80 >> (x % 8)
        mask += bytes(bits)
    return struct.pack('<IiiHHIIiiII', 40, wide, high * 2, 1, 32, 0, len(colour) + len(mask), 0, 0, 0, 0) + colour + mask


def main():
    source, out = os.path.join(HERE, 'app', 'icon.png'), os.path.join(HERE, 'app', 'dan.ico')
    pictures = []
    with tempfile.TemporaryDirectory() as tmp:
        for size in SIZES:
            small = os.path.join(tmp, '%d.png' % size)
            subprocess.run(['sips', '-z', str(size), str(size), source, '--out', small], check=True, stdout=subprocess.DEVNULL)
            png = open(small, 'rb').read()
            pictures.append((size, png if size == 256 else bitmap(png)))
    at = 6 + 16 * len(pictures)
    head, body = struct.pack('<HHH', 0, 1, len(pictures)), b''
    for size, data in pictures:
        head += struct.pack('<BBBBHHII', size & 255, size & 255, 0, 0, 1, 32, len(data), at + len(body))
        body += data
    open(out, 'wb').write(head + body)
    print('%s: %d sizes, %d bytes' % (os.path.relpath(out, HERE), len(pictures), len(head + body)))


if __name__ == '__main__':
    sys.exit(main())
