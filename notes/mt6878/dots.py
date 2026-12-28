# SPDX-License-Identifier: GPL-3.0-or-later
# Small near-black blobs in a screenshot that touch no large dark shape (text, icons).
import sys
import numpy as np
from PIL import Image
from scipy import ndimage as nd
for path in sys.argv[1:]:
    try:
        a = np.asarray(Image.open(path).convert('RGB')).astype(int)
    except Exception as e:
        print(path.split('/')[-1], 'unreadable', e); continue
    dark = a.max(axis=2) < 40
    lab, n = nd.label(dark, structure=np.ones((3, 3)))
    size = np.bincount(lab.ravel())
    boxes = nd.find_objects(lab)
    # The cards' edges are near x=44..130 and x=950..1036; icons start at x=94.
    hits = []
    for i, (ys, xs) in enumerate(boxes, 1):
        if size[i] <= 400 and (xs.stop <= 92 or xs.start >= 985) and ys.start > 120:
            hits.append((xs.start, ys.start, xs.stop - xs.start, ys.stop - ys.start, int(size[i])))
    print(path.split('/')[-1], a.shape[1], 'x', a.shape[0], 'dark blobs by the card edges:', len(hits), hits[:12])
