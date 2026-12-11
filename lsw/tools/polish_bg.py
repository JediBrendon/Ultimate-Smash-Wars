#!/usr/bin/env python3
"""Detail pass for the baked arena backdrops: gentle local-contrast + unsharp + fine film grain, then rebuilds the stage-select thumbnails.
usage: python3 tools/polish_bg.py gfx_pngs.tar        (rewrites the tar in place; it refuses to run twice - the tar carries a gfx/.polished marker)
       python3 tools/polish_bg.py gfx_pngs.tar --add DIR N [N...]   (polish DIR/bgN.ppm from pc/bake_bg and add bgN + thN to an already polished tar)
Run it again after re-baking backdrops (pc/bake_bg.c) and re-tarring the fresh PNGs."""
import io, sys, tarfile
import numpy as np
from PIL import Image, ImageFilter

def polish(im, seed):
    a = np.asarray(im.convert("RGB"), dtype=np.float32)
    blur = np.asarray(Image.fromarray(a.astype(np.uint8)).filter(ImageFilter.GaussianBlur(9)), dtype=np.float32)
    a = a + (a - blur) * 0.28                                              # local contrast: lifts texture in the mid frequencies
    im2 = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).filter(ImageFilter.UnsharpMask(radius=1.3, percent=75, threshold=2))
    a = np.asarray(im2, dtype=np.float32); rng = np.random.default_rng(seed)
    lum = a.mean(axis=2, keepdims=True) / 255.0
    grain = rng.normal(0, 2.0, a.shape[:2])[..., None] * (0.55 + 0.9 * (1 - np.abs(lum - 0.5) * 1.4))   # fine luminance grain, strongest in the mid tones
    return Image.fromarray(np.clip(a + grain, 0, 255).astype(np.uint8))

def main(path):
    tin = tarfile.open(path); names = tin.getnames()
    if "gfx/.polished" in names: print("already polished"); return
    out = {}
    for m in tin.getmembers():
        data = tin.extractfile(m).read(); out[m.name] = data
    for i in range(22):
        bg = Image.open(io.BytesIO(out["gfx/bg%d.png" % i])); p = polish(bg, 1000 + i).convert("RGBA")
        b = io.BytesIO(); p.save(b, "PNG"); out["gfx/bg%d.png" % i] = b.getvalue()
        th = p.resize((80, 36), Image.LANCZOS); b = io.BytesIO(); th.save(b, "PNG"); out["gfx/th%d.png" % i] = b.getvalue()
    out["gfx/.polished"] = b"1\n"
    tin.close()
    with tarfile.open(path, "w") as t:
        for n in sorted(out):
            ti = tarfile.TarInfo(n); ti.size = len(out[n]); ti.mtime = 0; t.addfile(ti, io.BytesIO(out[n]))
    print("polished", path)
def add(path, d, idx):
    tin = tarfile.open(path); out = {m.name: tin.extractfile(m).read() for m in tin.getmembers() if m.isfile()}; tin.close()
    for i in idx:
        p = polish(Image.open("%s/bg%d.ppm" % (d, i)), 1000 + i).convert("RGBA")
        b = io.BytesIO(); p.save(b, "PNG"); out["gfx/bg%d.png" % i] = b.getvalue()
        b = io.BytesIO(); p.resize((80, 36), Image.LANCZOS).save(b, "PNG"); out["gfx/th%d.png" % i] = b.getvalue()
    with tarfile.open(path, "w") as t:
        for n in sorted(out):
            ti = tarfile.TarInfo(n); ti.size = len(out[n]); ti.mtime = 0; t.addfile(ti, io.BytesIO(out[n]))
    print("added", idx, "to", path)
if len(sys.argv) > 2 and sys.argv[2] == "--add": add(sys.argv[1], sys.argv[3], [int(x) for x in sys.argv[4:]])
else: main(sys.argv[1])
