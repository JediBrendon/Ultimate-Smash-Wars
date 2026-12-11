#!/usr/bin/env python3
"""Pack gfx/*.png into pc_assets/assets.pak (PackBits-style RLE over 32-bit pixels).
Layout: "LSWP", u32 count, count * {char name[24]; u16 w,h; u32 off,size; u32 pad}, then data."""
import os, struct, sys
import numpy as np
from PIL import Image

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
gfx = os.path.join(root, "gfx"); out = os.path.join(root, "pc_assets"); os.makedirs(out, exist_ok=True)

def rle(px):                       # px: uint32 array
    res = bytearray(); n = len(px); i = 0; lit = []
    def flush():
        nonlocal lit
        while lit:
            chunk = lit[:128]; lit = lit[128:]
            res.append(len(chunk) - 1); res.extend(np.array(chunk, dtype="<u4").tobytes())
    while i < n:
        j = i + 1
        while j < n and j - i < 128 and px[j] == px[i]: j += 1
        if j - i >= 3:
            flush(); res.append(0x80 | (j - i - 1)); res.extend(struct.pack("<I", int(px[i]))); i = j
        else:
            lit.append(int(px[i])); i += 1
    flush(); return bytes(res)

names = sorted(f[:-4] for f in os.listdir(gfx) if f.endswith(".png"))
blobs, table, off = [], [], 8 + 40 * len(names)
for nm in names:
    im = Image.open(os.path.join(gfx, nm + ".png")).convert("RGBA"); w, h = im.size
    px = np.frombuffer(im.tobytes(), dtype="<u4"); data = rle(px)
    table.append(struct.pack("<24sHHIII", nm.encode(), w, h, off, len(data), 0)); blobs.append(data); off += len(data)
with open(os.path.join(out, "assets.pak"), "wb") as f:
    f.write(b"LSWP" + struct.pack("<I", len(names))); [f.write(t) for t in table]; [f.write(b) for b in blobs]
print(len(names), "images ->", off, "bytes")
