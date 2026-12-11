#!/usr/bin/env python3
"""Make icon.png (48x48, 3DS home-menu icon) and icon_pc.png (256x256)."""
import os
from PIL import Image, ImageDraw, ImageFont
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def make(size, path):
    S = size * 4; im = Image.new("RGB", (S, S)); d = ImageDraw.Draw(im)
    for y in range(S):
        t = y / S; d.line([(0, y), (S, y)], fill=(int(10 + 50 * t), int(14 + 30 * t), int(40 + 70 * t)))
    import random; random.seed(7)
    for _ in range(40): x, y = random.randrange(S), random.randrange(S); d.rectangle([x, y, x + 3, y + 3], fill=(220, 230, 255))
    d.ellipse([S * 0.55, S * 0.55, S * 1.3, S * 1.3], fill=(40, 60, 130))
    f = ImageFont.truetype("/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf", int(S * 0.34))
    for txt, yy in (("USW", 0.12),):
        w = d.textlength(txt, font=f); x = (S - w) / 2
        d.text((x + S * 0.012, S * yy + S * 0.012), txt, font=f, fill=(12, 18, 50)); d.text((x, S * yy), txt, font=f, fill=(255, 205, 60))
    d.line([(S * 0.2, S * 0.78), (S * 0.8, S * 0.45)], fill=(90, 255, 120), width=int(S * 0.04)); d.line([(S * 0.2, S * 0.78), (S * 0.8, S * 0.45)], fill=(255, 255, 255), width=int(S * 0.012))
    d.line([(S * 0.8, S * 0.78), (S * 0.2, S * 0.45)], fill=(255, 70, 70), width=int(S * 0.04)); d.line([(S * 0.8, S * 0.78), (S * 0.2, S * 0.45)], fill=(255, 255, 255), width=int(S * 0.012))
    im.resize((size, size), Image.LANCZOS).save(path)
make(48, os.path.join(root, "icon.png")); make(256, os.path.join(root, "icon_pc.png")); print("icons written")
