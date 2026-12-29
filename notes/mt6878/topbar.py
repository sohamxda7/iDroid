# SPDX-License-Identifier: GPL-3.0-or-later
# topbar.py PNG...: how bright the top of each screenshot is: rows 100 to 275 at five columns clear of the clock, the title and the back
# button. iOS's light Settings has none below 200 there; a bar shows as the rows that are below 128. (Own PNG reader: no Pillow here.)
import struct, sys, zlib
def png(p):
    d = open(p, 'rb').read(); i = 8; z = b''
    while i < len(d):
        n, t = struct.unpack('>I4s', d[i:i + 8]); b = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b'IHDR': w, h, depth, kind = struct.unpack('>IIBB', b[:10])
        if t == b'IDAT': z += b
    c = {2: 3, 6: 4}[kind]; assert depth == 8; r = zlib.decompressobj().decompress(z, (w * c + 1) * 340); s = w * c; out = []; q = bytearray(s)
    for y in range(340):
        f = r[y * (s + 1)]; l = bytearray(r[y * (s + 1) + 1:(y + 1) * (s + 1)])
        for x in range(s):
            a = l[x - c] if x >= c else 0; u = q[x]; e = q[x - c] if x >= c else 0
            if f == 1: l[x] = l[x] + a & 255
            elif f == 2: l[x] = l[x] + u & 255
            elif f == 3: l[x] = l[x] + (a + u >> 1) & 255
            elif f == 4:
                k = a + u - e; pa, pb, pc = abs(k - a), abs(k - u), abs(k - e); l[x] = l[x] + (a if pa <= pb and pa <= pc else u if pb <= pc else e) & 255
        out.append(l); q = l
    return w, h, c, out
for p in sys.argv[1:]:
    w, h, c, o = png(p); g = lambda x, y: sum(o[y][x * c:x * c + 3]) // 3
    m = [sorted(g(x, y) for x in (250, 330, 760, 840, 900))[2] for y in range(340)]; dark = [y for y in range(100, 330) if m[y] < 128]
    print(p.replace('\\', '/').split('/')[-1].ljust(26), f'{w}x{h}', 'at rows 110/150/200/240/270:', *(f'{m[y]:3d}' for y in (110, 150, 200, 240, 270)), f'  BAR rows {dark[0]}-{dark[-1]}' if len(dark) > 20 else '  no bar')
