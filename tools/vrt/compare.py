"""Pixel-compare two capture.py folders. A refactor that should not change the look must print IDENTICAL."""
import sys, os
import numpy as np
from PIL import Image
a_dir, b_dir = sys.argv[1], sys.argv[2]
bad = 0
for f in sorted(os.listdir(a_dir)):
    A = np.asarray(Image.open(os.path.join(a_dir, f)).convert('RGB')).astype(int)
    B = np.asarray(Image.open(os.path.join(b_dir, f)).convert('RGB')).astype(int)
    if A.shape != B.shape:
        print(f'{f:28} SIZE {A.shape} vs {B.shape}'); bad += 1; continue
    d = np.abs(A - B).max(axis=2)
    n = int((d > 2).sum())
    print(f'{f:28} max diff {int(d.max()):3}  pixels >2: {n}')
    bad += n > 0
print('IDENTICAL' if bad == 0 else f'{bad} screenshot(s) differ')
