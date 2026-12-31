# SPDX-License-Identifier: GPL-3.0-or-later
"""rawdiff.py RAW...: where pictures taken one after the other (screencap without -p) differ, as bands of rows and columns"""
import struct, sys
from PIL import Image, ImageChops
I = []
for f in sys.argv[1:]:
    b = open(f, 'rb').read(); w, h = struct.unpack('<II', b[:8]); o = len(b) - w * h * 4; I.append(Image.frombytes('RGBA', (w, h), b[o:]).convert('RGB'))
for a, b in zip(I, I[1:]):
    d = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v > 3 else 0); box = d.getbbox(); n = d.histogram()[255]
    rows = [y * 40 for y in range(d.height // 40 + 1) if d.crop((0, y * 40, d.width, min(d.height, y * 40 + 40))).getbbox()]
    print('changed', n, 'pixels, box', box, 'rows', rows[:12], '...' if len(rows) > 12 else '')
