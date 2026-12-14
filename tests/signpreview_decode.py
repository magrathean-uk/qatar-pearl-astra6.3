"""Independent stdlib PNG decoder for tests/check-signpreview.sh when ffmpeg is absent (Linux lane).
Decodes 8-bit RGB non-interlaced PNG to raw rgb24 and prints the given probe texels as "x y r g b ..."."""
import struct, sys, zlib

def decode(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        sys.exit("not a PNG: " + path)
    pos, idat, w = 8, [], 0
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8]); body = data[pos + 8:pos + 8 + n]; pos += 12 + n
        if kind == b"IHDR":
            w, h, depth, ctype, _, _, inter = struct.unpack(">IIBBBBB", body)
            if (depth, ctype, inter) != (8, 2, 0):
                sys.exit("unsupported PNG format")
        elif kind == b"IDAT":
            idat.append(body)
    raw, bpp, stride = zlib.decompress(b"".join(idat)), 3, w * 3
    out, prev = bytearray(), bytearray(stride)
    for y in range(h):
        f, row = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        if f == 1:
            for i in range(bpp, stride): row[i] = (row[i] + row[i - bpp]) & 255
        elif f == 2:
            row = bytearray((a + b) & 255 for a, b in zip(row, prev))
        elif f == 3:
            for i in range(stride): row[i] = (row[i] + ((row[i - bpp] if i >= bpp else 0) + prev[i]) // 2) & 255
        elif f == 4:
            for i in range(stride):
                a = row[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
                p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        out += row; prev = row
    return w, out

if __name__ == "__main__":
    w, px = decode(sys.argv[1])
    open(sys.argv[2], "wb").write(px)
    xy = [int(v) for v in sys.argv[3:]]
    print(" ".join("%d %d %d %d %d" % ((x, y) + tuple(px[(y * w + x) * 3:(y * w + x) * 3 + 3])) for x, y in zip(xy[::2], xy[1::2])))
