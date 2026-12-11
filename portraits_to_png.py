"""Converts the PPM written by pc/make_portraits into gfx/portraits.png (RGBA). usage: portraits_to_png.py in.ppm out.png"""
import sys
from PIL import Image
Image.open(sys.argv[1]).convert("RGBA").save(sys.argv[2])
