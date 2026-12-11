"""Stage backgrounds, title logo/background, bitmap font and character portraits."""
import math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import art

W, H = 400, 240

def grad(stops, h=H, w=W):
    """vertical gradient from [(pos 0..1, (r,g,b)), ...]"""
    arr = np.zeros((h, w, 3), dtype=np.float32)
    ys = np.linspace(0, 1, h)
    for c in range(3):
        arr[:, :, c] = np.interp(ys, [p for p, _ in stops], [col[c] for _, col in stops])[:, None]
    return Image.fromarray(arr.astype(np.uint8), "RGB").convert("RGBA")

def stars(img, n, seed, ymax=None, bright=(160, 255)):
    rnd = random.Random(seed); d = ImageDraw.Draw(img); ymax = ymax or img.height
    for _ in range(n):
        x, y = rnd.randrange(img.width), rnd.randrange(ymax)
        v = rnd.randint(*bright); d.point((x, y), fill=(v, v, min(255, v + 20), 255))
        if rnd.random() < 0.07: d.point((x + 1, y), fill=(v, v, v, 200)); d.point((x, y + 1), fill=(v, v, v, 200))

def blur_glow(img, box, col, radius, alpha=160):
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).ellipse(box, fill=col + (alpha,))
    return Image.alpha_composite(img, layer.filter(ImageFilter.GaussianBlur(radius)))

def ridge(img, base, amp, col, seed, rough=3, step=4):
    rnd = random.Random(seed); d = ImageDraw.Draw(img)
    pts = [(0, img.height)]; y = base; ph = rnd.random() * 6
    for x in range(0, img.width + step, step):
        y = base + math.sin(x * 0.02 + ph) * amp + math.sin(x * 0.07 + ph * 2) * amp * 0.4 + rnd.uniform(-rough, rough)
        pts.append((x, y))
    pts.append((img.width, img.height)); d.polygon(pts, fill=col + (255,))

def bg_arena():
    img = grad([(0, (18, 12, 56)), (0.45, (104, 52, 120)), (0.72, (240, 150, 96)), (1, (255, 200, 130))])
    stars(img, 140, 1, ymax=130)
    img = blur_glow(img, (240, 40, 330, 130), (255, 230, 190), 14, 190)
    d = ImageDraw.Draw(img); d.ellipse((252, 52, 318, 118), fill=(250, 226, 190, 255)); d.ellipse((270, 62, 316, 108), fill=(228, 190, 160, 255))
    ridge(img, 168, 14, (84, 50, 100), 3); ridge(img, 188, 10, (58, 36, 80), 5, 2)
    rnd = random.Random(9)
    for cx, cy in ((70, 100), (150, 70), (360, 150)):                       # floating rocks
        d.polygon([(cx - 18, cy), (cx + 18, cy), (cx + 10, cy + 6), (cx, cy + 20), (cx - 8, cy + 8)], fill=(70, 46, 90, 255))
        d.rectangle((cx - 18, cy - 2, cx + 18, cy + 1), fill=(120, 90, 130, 255))
    ridge(img, 214, 6, (34, 22, 56), 7, 1)
    return img

def bg_trench():
    img = grad([(0, (14, 16, 24)), (0.55, (36, 40, 54)), (1, (70, 74, 88))])
    d = ImageDraw.Draw(img); vx, vy = 200, 96
    for i in range(-14, 15):                                               # perspective floor lines
        d.line([(vx, vy), (vx + i * 70, H)], fill=(52, 58, 76, 255), width=1)
    for k in range(1, 12):
        y = vy + (H - vy) * (k / 12) ** 1.7
        d.line([(0, y), (W, y)], fill=(46, 52, 70, 255), width=1)
    d.rectangle((0, 0, 80, H), fill=(26, 28, 38, 255)); d.rectangle((W - 80, 0, W, H), fill=(26, 28, 38, 255))   # trench walls
    for x0 in (0, W - 80):
        for k in range(0, H, 16):
            d.rectangle((x0 + 4, k + 2, x0 + 74, k + 12), outline=(50, 56, 72, 255))
            for j in range(6):
                if (k + j * 7 + x0) % 5 == 0: d.rectangle((x0 + 8 + j * 11, k + 5, x0 + 11 + j * 11, k + 8), fill=(255, 190, 90, 255))
    img = blur_glow(img, (150, 70, 250, 120), (255, 90, 60), 18, 90)
    for tx in (96, 304):                                                   # turrets
        d.polygon([(tx - 7, 120), (tx + 7, 120), (tx + 4, 108), (tx - 4, 108)], fill=(90, 94, 110, 255)); d.line([(tx, 112), (tx + (10 if tx < 200 else -10), 100)], fill=(150, 154, 170, 255), width=2)
    return img

def bg_theed():
    img = grad([(0, (8, 22, 30)), (0.5, (16, 52, 62)), (1, (30, 84, 88))])
    img = blur_glow(img, (130, 20, 270, 200), (110, 255, 210), 26, 150)
    d = ImageDraw.Draw(img)
    for k in range(-6, 7):                                                  # light shafts
        d.polygon([(200 + k * 6, 40), (200 + k * 6 + 3, 40), (200 + k * 40 + 6, 240), (200 + k * 40 - 6, 240)], fill=(150, 255, 220, 9))
    for i, x in enumerate(range(10, 400, 78)):                              # arches + pillars
        d.rectangle((x, 30, x + 14, H), fill=(14, 40, 48, 255)); d.rectangle((x + 2, 30, x + 5, H), fill=(34, 80, 88, 255))
        d.arc((x - 30, 8, x + 44, 100), 180, 360, fill=(22, 62, 70, 255), width=5)
    d.rectangle((176, 80, 224, 200), fill=(8, 26, 32, 255)); d.rectangle((184, 90, 216, 190), fill=(120, 255, 220, 255)); d.rectangle((192, 90, 208, 190), fill=(235, 255, 245, 255))
    for k in range(0, H, 10): d.line([(184, 92 + k), (216, 92 + k)], fill=(70, 200, 170, 255)) if 92 + k < 190 else None
    d.rectangle((0, 206, W, H), fill=(10, 30, 38, 255))
    return img

def bg_mustafar():
    img = grad([(0, (10, 4, 6)), (0.5, (70, 14, 10)), (0.85, (200, 70, 18)), (1, (255, 150, 40))])
    img = blur_glow(img, (60, 130, 340, 260), (255, 140, 30), 28, 190)
    d = ImageDraw.Draw(img)
    for cx, h_ in ((70, 96), (330, 120), (200, 70)):                          # volcanoes with lava streaks
        d.polygon([(cx - 90, 205), (cx - 14, 205 - h_), (cx + 14, 205 - h_), (cx + 90, 205)], fill=(24, 10, 10, 255))
        d.polygon([(cx - 6, 205 - h_), (cx + 6, 205 - h_), (cx + 16, 205), (cx - 16, 205)], fill=(230, 80, 20, 255))
    rnd = random.Random(4)
    for _ in range(80):
        x, y = rnd.randrange(W), rnd.randrange(30, 190); v = rnd.randint(150, 255)
        d.point((x, y), fill=(255, v, 40, 255))
    d.rectangle((0, 205, W, H), fill=(255, 110, 20, 255))
    for k in range(0, W, 14): d.line([(k, 210 + (k % 3) * 6), (k + 10, 214 + (k % 5) * 4)], fill=(255, 210, 90, 255), width=2)
    return img

def bg_hoth():
    img = grad([(0, (130, 164, 205)), (0.6, (206, 224, 244)), (1, (244, 250, 255))])
    d = ImageDraw.Draw(img)
    ridge(img, 150, 14, (196, 214, 236), 11); ridge(img, 172, 10, (222, 234, 248), 12); ridge(img, 196, 6, (246, 250, 255), 13)
    for ax in (84, 250):                                                     # AT-ATs
        c = (96, 106, 126, 255); y0 = 138
        d.rectangle((ax, y0, ax + 38, y0 + 12), fill=c); d.rectangle((ax + 30, y0 - 8, ax + 48, y0 + 5), fill=c)
        for lx in (ax + 4, ax + 14, ax + 26, ax + 34): d.line([(lx, y0 + 12), (lx + 2, y0 + 32)], fill=c, width=3)
        d.line([(ax + 48, y0 - 2), (ax + 56, y0 - 2)], fill=(200, 60, 40, 255), width=1)
    rnd = random.Random(8)
    for _ in range(130): d.point((rnd.randrange(W), rnd.randrange(H)), fill=(255, 255, 255, 255))
    return img

def bg_cloud():
    img = grad([(0, (96, 70, 140)), (0.45, (232, 120, 140)), (0.8, (255, 190, 130)), (1, (255, 226, 170))])
    img = blur_glow(img, (270, 100, 400, 210), (255, 235, 170), 22, 200)
    d = ImageDraw.Draw(img); rnd = random.Random(21)
    for layer, (y, col) in enumerate(((120, (255, 170, 150, 150)), (160, (255, 200, 170, 190)), (200, (255, 230, 200, 255)))):
        for _ in range(9):
            cx = rnd.randrange(-20, W + 20); cy = y + rnd.randrange(-10, 14)
            for k in range(5): d.ellipse((cx - 36 + k * 15, cy - 11 - (k % 2) * 5, cx + 5 + k * 15, cy + 12), fill=col)
    for tx, th in ((60, 104), (130, 140), (300, 120), (360, 90)):          # towers
        d.rectangle((tx - 8, 205 - th, tx + 8, 205), fill=(60, 44, 90, 255)); d.polygon([(tx - 10, 205 - th), (tx, 193 - th), (tx + 10, 205 - th)], fill=(80, 58, 110, 255))
        for k in range(205 - th + 8, 200, 12): d.rectangle((tx - 3, k, tx + 3, k + 4), fill=(255, 220, 130, 255))
    d.rectangle((0, 205, W, H), fill=(255, 232, 190, 255))
    return img


def _sun(img, cx, cy, r, col, glow=(255, 240, 200)):
    img = blur_glow(img, (cx - r * 2, cy - r * 2, cx + r * 2, cy + r * 2), glow, r, 170)
    ImageDraw.Draw(img).ellipse((cx - r, cy - r, cx + r, cy + r), fill=col + (255,)); return img

def _trees(img, base, seed, col, hmin=40, hmax=90, spacing=22, wide=7):
    rnd = random.Random(seed); d = ImageDraw.Draw(img)
    for x in range(-10, W + 10, spacing):
        x += rnd.randint(-6, 6); h = rnd.randint(hmin, hmax)
        d.rectangle((x - wide // 2, base - h, x + wide // 2, base + 40), fill=col + (255,))
        d.ellipse((x - wide * 3, base - h - 14, x + wide * 3, base - h + 14), fill=col + (255,))

def _clouds(img, y, n, col, seed, size=30):
    rnd = random.Random(seed); d = ImageDraw.Draw(img)
    for _ in range(n):
        cx = rnd.randrange(-10, W + 10); cy = y + rnd.randint(-10, 10)
        for k in range(4): d.ellipse((cx + k * size // 2, cy - size // 3 - (k % 2) * 4, cx + k * size // 2 + size, cy + size // 3), fill=col)

def bg_tatooine():
    img = grad([(0, (92, 150, 214)), (0.55, (240, 214, 150)), (1, (250, 190, 100))])
    img = _sun(img, 120, 70, 14, (255, 250, 220)); img = _sun(img, 160, 86, 10, (255, 230, 170))
    ridge(img, 160, 10, (206, 150, 80), 31); ridge(img, 184, 8, (190, 128, 66), 32); ridge(img, 208, 5, (166, 108, 54), 33)
    d = ImageDraw.Draw(img)
    for x, w in ((300, 44), (60, 30)):                                       # moisture farm domes
        d.pieslice((x, 168, x + w, 168 + w), 180, 360, fill=(226, 208, 176, 255)); d.rectangle((x - 2, 168 + w // 2 - 1, x + w + 2, 168 + w // 2 + 3), fill=(176, 150, 112, 255))
    return img

def bg_endor():
    img = grad([(0, (30, 52, 40)), (0.5, (60, 100, 60)), (1, (34, 56, 34))])
    img = blur_glow(img, (150, -40, 300, 80), (220, 255, 190), 30, 150)
    _trees(img, 150, 41, (24, 40, 26), 90, 160, 34, 16); _trees(img, 190, 42, (16, 30, 20), 70, 120, 26, 12)
    d = ImageDraw.Draw(img); rnd = random.Random(7)
    for _ in range(40): d.point((rnd.randrange(W), rnd.randrange(150)), fill=(220, 255, 170, 255))
    for x in (90, 250, 340):                                                 # ewok huts
        d.polygon([(x, 120), (x + 22, 120), (x + 11, 104)], fill=(120, 90, 54, 255)); d.rectangle((x + 2, 120, x + 20, 132), fill=(86, 62, 40, 255)); d.rectangle((x + 9, 124, x + 13, 132), fill=(255, 210, 120, 255))
    ridge(img, 214, 4, (14, 26, 16), 43, 1)
    return img

def bg_geonosis():
    img = grad([(0, (150, 70, 40)), (0.5, (214, 120, 70)), (1, (180, 90, 50))])
    img = _sun(img, 300, 60, 18, (255, 220, 180))
    ridge(img, 150, 18, (150, 66, 40), 51, 5); ridge(img, 176, 12, (128, 54, 34), 52, 4); ridge(img, 204, 6, (96, 40, 28), 53, 2)
    d = ImageDraw.Draw(img)
    for x, h in ((50, 70), (110, 50), (330, 80), (370, 56)):                 # hive spires
        d.polygon([(x - 12, 186), (x + 12, 186), (x + 6, 186 - h), (x - 6, 186 - h)], fill=(110, 48, 32, 255))
        for k in range(186 - h + 8, 180, 12): d.rectangle((x - 2, k, x + 2, k + 3), fill=(255, 190, 110, 255))
    for x in (140, 200, 260):                                                # droid gunships silhouette
        d.polygon([(x, 70), (x + 16, 74), (x + 6, 80)], fill=(60, 36, 30, 255))
    return img

def bg_kamino():
    img = grad([(0, (30, 38, 58)), (0.55, (70, 84, 108)), (1, (46, 62, 86))])
    _clouds(img, 40, 7, (50, 60, 80, 255), 61, 44); _clouds(img, 90, 6, (64, 76, 100, 255), 62, 40)
    d = ImageDraw.Draw(img)
    for x, h in ((70, 110), (200, 140), (330, 100)):                         # stilt cities
        d.rectangle((x - 5, 214 - h, x + 5, 214), fill=(214, 222, 232, 255)); d.ellipse((x - 26, 214 - h - 8, x + 26, 214 - h + 8), fill=(230, 236, 244, 255))
        for k in range(-3, 4): d.rectangle((x + k * 7 - 1, 214 - h - 2, x + k * 7 + 1, 214 - h + 2), fill=(255, 240, 160, 255))
    d.rectangle((0, 206, W, H), fill=(24, 38, 62, 255))
    for y in range(208, H, 5): d.line([(0, y), (W, y)], fill=(60, 84, 116, 255))
    rnd = random.Random(3)
    for _ in range(150):
        x, y = rnd.randrange(W), rnd.randrange(210); d.line([(x, y), (x - 3, y + 8)], fill=(150, 170, 200, 255))
    return img

def bg_coruscant():
    img = grad([(0, (10, 8, 34)), (0.5, (60, 34, 90)), (1, (240, 130, 90))])
    stars(img, 70, 71, ymax=80)
    d = ImageDraw.Draw(img); rnd = random.Random(72)
    for layer, (base, col, wmin, wmax, hmin, hmax) in enumerate((((190, (50, 34, 86), 14, 28, 60, 130)), ((210, (28, 18, 52), 18, 34, 80, 170)))):
        x = -10
        while x < W:
            w = rnd.randint(wmin, wmax); h = rnd.randint(hmin, hmax)
            d.rectangle((x, base - h, x + w, H), fill=col + (255,))
            for yy in range(base - h + 6, base, 9):
                for xx in range(x + 3, x + w - 3, 6):
                    if rnd.random() < 0.5: d.point((xx, yy), fill=(255, 214, 130, 255))
            x += w + rnd.randint(2, 8)
    for y, c in ((120, (255, 220, 120)), (150, (255, 120, 80))):             # speeder lanes
        for x in range(0, W, 38): d.line([(x, y), (x + 8, y)], fill=c + (255,), width=1)
    return img

def bg_naboo():
    img = grad([(0, (110, 170, 226)), (0.6, (200, 226, 244)), (1, (236, 244, 250))])
    _clouds(img, 40, 6, (255, 255, 255, 255), 81, 40)
    ridge(img, 160, 10, (110, 168, 120), 82); ridge(img, 184, 6, (80, 140, 96), 83)
    d = ImageDraw.Draw(img)
    for x, h in ((120, 56), (200, 80), (280, 60)):                           # Theed domes
        d.rectangle((x - 10, 184 - h, x + 10, 184), fill=(236, 224, 196, 255)); d.pieslice((x - 14, 184 - h - 14, x + 14, 184 - h + 14), 180, 360, fill=(110, 174, 160, 255))
    d.rectangle((90, 164, 310, 186), fill=(230, 216, 186, 255))
    for x in range(98, 306, 14): d.rectangle((x, 168, x + 5, 186), fill=(190, 172, 140, 255))
    d.rectangle((0, 196, W, H), fill=(120, 186, 140, 255))
    return img

def bg_kashyyyk():
    img = grad([(0, (28, 70, 90)), (0.5, (60, 130, 120)), (1, (24, 70, 56))])
    img = blur_glow(img, (200, -50, 380, 90), (230, 255, 200), 32, 130)
    _trees(img, 170, 91, (46, 70, 44), 120, 200, 40, 26); _trees(img, 200, 92, (28, 46, 30), 100, 150, 30, 20)
    d = ImageDraw.Draw(img)
    for x, y in ((80, 100), (240, 120), (330, 90)):                          # wookiee platforms
        d.rectangle((x - 22, y, x + 22, y + 5), fill=(120, 84, 50, 255)); d.polygon([(x - 14, y), (x + 14, y), (x + 8, y - 14), (x - 8, y - 14)], fill=(150, 108, 66, 255))
        d.rectangle((x - 3, y - 9, x + 3, y), fill=(255, 210, 120, 255))
    return img

def bg_jedha():
    img = grad([(0, (140, 120, 150)), (0.5, (230, 190, 150)), (1, (210, 160, 110))])
    img = _sun(img, 90, 70, 12, (255, 244, 220))
    ridge(img, 150, 14, (190, 148, 110), 101); ridge(img, 180, 8, (160, 120, 90), 102)
    d = ImageDraw.Draw(img)
    for x, h in ((240, 80), (200, 50), (290, 60)):                           # temple ruins
        d.rectangle((x - 16, 190 - h, x + 16, 190), fill=(176, 140, 104, 255)); d.polygon([(x - 18, 190 - h), (x + 18, 190 - h), (x + 10, 182 - h), (x - 10, 182 - h)], fill=(196, 160, 120, 255))
        for k in range(x - 12, x + 14, 8): d.rectangle((k, 196 - h, k + 3, 190), fill=(140, 108, 80, 255))
    d.ellipse((300, 24, 380, 104), fill=(220, 210, 220, 255)); d.ellipse((310, 30, 390, 104), fill=(130, 110, 130, 255))   # shattered moon
    ridge(img, 214, 5, (120, 88, 66), 103, 2)
    return img

def bg_dagobah():
    img = grad([(0, (30, 44, 40)), (0.5, (66, 92, 70)), (1, (34, 46, 34))])
    d = ImageDraw.Draw(img); rnd = random.Random(111)
    img = blur_glow(img, (60, 80, 340, 240), (160, 200, 150), 36, 90); d = ImageDraw.Draw(img)
    for x in range(-10, W + 20, 28):                                         # gnarled trees with roots
        h = rnd.randint(110, 190); d.rectangle((x - 5, 214 - h, x + 5, 214), fill=(30, 36, 26, 255))
        for k in range(3): d.line([(x, 214 - h + 20 * k), (x + rnd.randint(-26, 26), 214 - h + 20 * k - 18)], fill=(30, 36, 26, 255), width=3)
        d.ellipse((x - 22, 214 - h - 10, x + 22, 214 - h + 20), fill=(40, 62, 40, 255))
    d.polygon([(310, 190), (350, 190), (340, 166), (320, 166)], fill=(110, 86, 60, 255)); d.rectangle((326, 176, 334, 190), fill=(255, 210, 130, 255))   # Yoda's hut
    d.rectangle((0, 206, W, H), fill=(30, 44, 36, 255))
    for y in range(208, H, 6): d.line([(0, y), (W, y)], fill=(54, 80, 60, 255))
    for _ in range(30): d.point((rnd.randrange(W), rnd.randrange(130)), fill=(200, 255, 160, 255))
    return img

def bg_sailbarge():
    img = grad([(0, (210, 120, 70)), (0.55, (250, 190, 110)), (1, (240, 214, 150))])
    img = _sun(img, 320, 90, 22, (255, 240, 200))
    ridge(img, 170, 10, (220, 160, 96), 121); ridge(img, 196, 6, (200, 140, 80), 122)
    d = ImageDraw.Draw(img)
    d.ellipse((120, 188, 280, 240), fill=(70, 40, 30, 255)); d.ellipse((150, 196, 250, 232), fill=(30, 14, 12, 255))   # sarlacc pit
    for k in range(10): d.line([(150 + k * 10, 206), (154 + k * 10, 212)], fill=(230, 220, 190, 255))
    d.polygon([(30, 130), (90, 130), (80, 148), (40, 148)], fill=(86, 62, 44, 255)); d.line([(60, 130), (60, 90)], fill=(70, 50, 36, 255), width=2); d.polygon([(60, 92), (88, 124), (60, 124)], fill=(220, 200, 160, 255))
    return img

def bg_yavin():
    img = grad([(0, (10, 30, 24)), (0.5, (30, 90, 56)), (1, (16, 50, 34))])
    d = ImageDraw.Draw(img)
    img = _sun(img, 250, 60, 30, (240, 170, 90), (255, 190, 100)); d = ImageDraw.Draw(img)
    for r, c in ((30, (240, 170, 90)),): d.ellipse((250 - r, 60 - r, 250 + r, 60 + r), fill=c + (255,))
    for y in (46, 56, 66): d.arc((222, y - 8, 278, y + 8), 0, 360, fill=(200, 120, 60, 255))
    _trees(img, 180, 131, (14, 44, 28), 60, 120, 30, 14)
    d.polygon([(40, 210), (130, 210), (112, 120), (58, 120)], fill=(96, 112, 84, 255))      # stepped temple
    for k in range(5): d.rectangle((58 - k * 3, 120 + k * 18, 112 + k * 3, 128 + k * 18), fill=(120, 136, 104, 255))
    d.rectangle((72, 108, 98, 122), fill=(130, 146, 112, 255)); d.rectangle((80, 112, 90, 122), fill=(30, 40, 30, 255))
    d.rectangle((0, 210, W, H), fill=(12, 34, 24, 255))
    return img

def bg_scarif():
    img = grad([(0, (60, 160, 210)), (0.55, (170, 226, 236)), (1, (250, 240, 200))])
    _clouds(img, 40, 5, (255, 255, 255, 255), 141, 36)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 150, W, 196), fill=(60, 170, 200, 255))
    for y in range(152, 196, 5): d.line([(0, y), (W, y)], fill=(130, 214, 226, 255))
    for x in range(20, 400, 70):                                             # palms
        d.line([(x, 190), (x + 4, 140)], fill=(110, 86, 56, 255), width=3)
        for a in (-1.0, -0.4, 0.2, 0.9): d.line([(x + 4, 140), (x + 4 + 22 * math.cos(a + 3.3), 140 + 14 * math.sin(a + 3.3))], fill=(44, 130, 70, 255), width=2)
    d.polygon([(300, 150), (340, 150), (330, 70), (310, 70)], fill=(210, 216, 224, 255)); d.rectangle((306, 60, 334, 72), fill=(236, 240, 246, 255))   # citadel tower
    d.rectangle((0, 196, W, H), fill=(246, 232, 190, 255))
    for y in range(200, H, 6): d.line([(0, y), (W, y)], fill=(228, 212, 166, 255))
    return img

def bg_starkiller():
    img = grad([(0, (180, 220, 255)), (0.45, (236, 246, 255)), (1, (200, 226, 246))])
    d = ImageDraw.Draw(img); rnd = random.Random(151)
    img = blur_glow(img, (130, 0, 270, 80), (255, 80, 60), 14, 200); d = ImageDraw.Draw(img)
    d.ellipse((190, 28, 210, 48), fill=(255, 220, 200, 255))
    for k in range(8): d.line([(200, 38), (200 + rnd.randint(-90, 90), 150)], fill=(255, 90, 60, 90), width=1)   # superweapon beam
    for x in range(-10, W, 22):                                              # snow pines
        h = rnd.randint(30, 80); d.polygon([(x - 12, 190), (x + 12, 190), (x, 190 - h)], fill=(40, 70, 70, 255)); d.polygon([(x - 8, 190 - h * 0.5), (x + 8, 190 - h * 0.5), (x, 190 - h)], fill=(240, 250, 255, 255))
    d.rectangle((0, 190, W, H), fill=(236, 244, 252, 255))
    d.rectangle((120, 150, 280, 192), fill=(70, 76, 96, 255)); d.rectangle((130, 140, 270, 152), fill=(96, 102, 124, 255))
    for x in range(134, 270, 12): d.rectangle((x, 160, x + 5, 164), fill=(255, 110, 80, 255))
    return img

def bg_takodana():
    img = grad([(0, (60, 130, 200)), (0.55, (150, 210, 226)), (1, (120, 180, 130))])
    _clouds(img, 36, 5, (255, 255, 255, 255), 161, 38)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 150, W, 190), fill=(56, 140, 190, 255))
    for y in range(152, 190, 5): d.line([(0, y), (W, y)], fill=(120, 190, 220, 255))
    ridge(img, 170, 10, (70, 130, 76), 162); d = ImageDraw.Draw(img)
    d.rectangle((140, 100, 260, 172), fill=(150, 144, 128, 255)); d.polygon([(140, 100), (260, 100), (250, 90), (150, 90)], fill=(170, 164, 148, 255))
    for x in range(146, 256, 16): d.rectangle((x, 112, x + 8, 150), fill=(40, 52, 70, 255)); d.arc((x, 106, x + 8, 118), 180, 360, fill=(40, 52, 70, 255))
    d.rectangle((120, 80, 150, 172), fill=(130, 124, 108, 255)); d.rectangle((250, 70, 282, 172), fill=(130, 124, 108, 255))
    d.rectangle((0, 190, W, H), fill=(58, 120, 70, 255)); ridge(img, 206, 5, (40, 96, 56), 163, 2)
    return img

def bg_mandalore():
    img = grad([(0, (16, 20, 44)), (0.5, (50, 60, 104)), (1, (190, 150, 130))])
    stars(img, 100, 171, ymax=100); d = ImageDraw.Draw(img); rnd = random.Random(172)
    img = _sun(img, 330, 50, 12, (230, 236, 255), (170, 190, 255)); d = ImageDraw.Draw(img)
    for x, r in ((70, 40), (180, 56), (300, 36)):                            # glass domes
        d.pieslice((x - r, 190 - r, x + r, 190 + r), 180, 360, fill=(150, 190, 220, 120)); d.arc((x - r, 190 - r, x + r, 190 + r), 180, 360, fill=(200, 230, 255, 255))
        for k in range(-3, 4): d.rectangle((x + k * r // 4 - 2, 190 - r // 3, x + k * r // 4 + 2, 190), fill=(90, 110, 150, 255))
        d.polygon([(x - 6, 190 - r // 2), (x + 6, 190 - r // 2), (x, 190 - r // 2 - 10)], fill=(220, 130, 70, 255))
    d.rectangle((0, 190, W, H), fill=(90, 80, 100, 255)); ridge(img, 206, 4, (58, 52, 74), 173, 1)
    return img

def bg_exegol():
    img = grad([(0, (10, 4, 22)), (0.5, (56, 18, 70)), (1, (20, 8, 32))])
    d = ImageDraw.Draw(img); rnd = random.Random(181)
    for _ in range(5):                                                       # lightning bolts
        x = rnd.randrange(40, 360); y = 0; pts = [(x, y)]
        while y < 150: x += rnd.randint(-14, 14); y += rnd.randint(10, 22); pts.append((x, y))
        d.line(pts, fill=(190, 120, 255, 255), width=1)
    img = blur_glow(img, (120, 20, 280, 120), (180, 80, 255), 24, 90); d = ImageDraw.Draw(img)
    ridge(img, 160, 16, (40, 14, 54), 182, 5); ridge(img, 190, 10, (26, 8, 38), 183, 3)
    for x, h in ((70, 80), (180, 110), (310, 90)):                           # sith spires
        d.polygon([(x - 14, 200), (x + 14, 200), (x + 4, 200 - h), (x - 4, 200 - h)], fill=(30, 10, 44, 255)); d.line([(x, 200 - h), (x, 200 - h - 10)], fill=(220, 60, 80, 255), width=2)
    d.rectangle((0, 206, W, H), fill=(14, 4, 22, 255))
    return img

BGS = [bg_arena, bg_trench, bg_theed, bg_mustafar, bg_hoth, bg_cloud, bg_tatooine, bg_endor, bg_geonosis, bg_kamino, bg_coruscant, bg_naboo, bg_kashyyyk, bg_jedha, bg_dagobah, bg_sailbarge, bg_yavin, bg_scarif, bg_starkiller, bg_takodana, bg_mandalore, bg_exegol]

def title_bg():
    img = grad([(0, (6, 8, 26)), (0.6, (22, 20, 64)), (1, (70, 34, 90))])
    stars(img, 260, 5)
    img = blur_glow(img, (-60, 120, 260, 360), (110, 80, 200), 40, 120)
    img = blur_glow(img, (240, 160, 460, 340), (60, 130, 220), 34, 100)
    d = ImageDraw.Draw(img)
    d.ellipse((290, 130, 420, 260), fill=(26, 40, 90, 255)); d.ellipse((300, 140, 420, 260), fill=(40, 70, 130, 255))   # planet
    d.arc((260, 160, 450, 215), 190, 350, fill=(200, 190, 240, 200), width=2)
    ridge(img, 222, 5, (10, 8, 26), 31, 1)
    return img

def make_logo():
    """ULTIMATE / SMASH WARS, metallic gold with a deep-blue outline and drop shadow."""
    big = Image.new("RGBA", (512 * 3, 150 * 3), (0, 0, 0, 0))
    f1 = ImageFont.truetype("/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf", 60 * 3)
    f2 = ImageFont.truetype("/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf", 46 * 3)
    def layer(text, font, y, spacing):
        im = Image.new("L", big.size, 0); d = ImageDraw.Draw(im)
        w = sum(d.textlength(c, font=font) + spacing for c in text) - spacing
        x = (big.width - w) / 2
        for c in text:
            d.text((x, y), c, font=font, fill=255); x += d.textlength(c, font=font) + spacing
        return im
    m1 = layer("ULTIMATE", f1, 0, 14); m2 = layer("SMASH WARS", f2, 62 * 3, 14)
    mask = ImageChops.lighter(m1, m2)
    outline = mask.filter(ImageFilter.MaxFilter(21))
    shadow = outline.filter(ImageFilter.MaxFilter(9))
    out = Image.new("RGBA", big.size, (0, 0, 0, 0))
    out.paste((8, 10, 40, 200), (6, 10), shadow)
    out.paste((22, 40, 130, 255), (0, 0), outline)
    fill = Image.new("RGBA", big.size)
    arr = np.zeros((big.height, big.width, 4), np.uint8)
    ys = np.arange(big.height)[:, None] / big.height
    top = np.array([255, 245, 170]); mid = np.array([255, 190, 40]); bot = np.array([200, 100, 10])
    t = np.clip(ys * 2, 0, 1)
    col = np.where(ys < 0.5, top * (1 - t) + mid * t, mid * (1 - (ys - 0.5) * 2) + bot * ((ys - 0.5) * 2))
    arr[..., :3] = col.astype(np.uint8)[:, None, :]; arr[..., 3] = 255
    fill = Image.fromarray(arr, "RGBA")
    out.paste(fill, (0, 0), mask)
    shine = Image.new("L", big.size, 0); ImageDraw.Draw(shine).polygon([(0, 0), (big.width, 0), (big.width, 38 * 3), (0, 52 * 3)], fill=90)
    out.paste((255, 255, 255, 255), (0, 0), ImageChops.multiply(mask, shine))
    return out.resize((512, 150), Image.LANCZOS)

GLYPH_W, GLYPH_H = 7, 12      # logical size used by the game
GLYPH_SRC = 2                 # font texture is drawn at 2x and anti-aliased, then scaled down smoothly
def make_font():
    k = GLYPH_SRC
    f = ImageFont.truetype("/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf", 11 * k + 1)
    img = Image.new("RGBA", (16 * GLYPH_W * k, 6 * GLYPH_H * k), (0, 0, 0, 0)); d = ImageDraw.Draw(img)
    for i in range(95):
        ch = chr(32 + i); x, y = (i % 16) * GLYPH_W * k, (i // 16) * GLYPH_H * k
        d.text((x, y - k), ch, font=f, fill=(255, 255, 255, 255))
    return img

PORT_SRC = 72                 # portrait texture tile (shown at 36 logical px, smoothly scaled)
def make_portraits(order, data, looks):
    P = PORT_SRC; S_ = art.S
    sheet = Image.new("RGBA", (8 * P, 5 * P), (0, 0, 0, 0))
    for i, cid in enumerate(order):
        spec = looks.build_spec(cid, data, 0)
        poses = art.poses_for(spec["weapon"]); pose = poses["idle0"]
        sk = art.skeleton(spec, pose)
        cv = art.Cv(); body = spec.get("body", "humanoid")
        if body == "droid": art.draw_droid(cv, spec, pose)
        elif body == "hutt": art.draw_hutt(cv, spec, pose)
        else: art.draw_humanoid(cv, spec, pose)
        hi = art.finalize_hi(cv)
        hx = 32 + sk["head"][0]; hy = 54 + sk["head"][1] + sk["dy"]
        if body == "hutt": hx, hy = 41, 23
        if body == "droid": hx, hy = 32, 40
        box = (int(round((hx - 9) * S_)), int(round((hy - 7) * S_)), int(round((hx + 9) * S_)), int(round((hy + 11) * S_)))
        crop = hi.crop(box).convert("RGBa").resize((P, P), Image.LANCZOS).convert("RGBA")
        base = tuple(int(v * 0.35) for v in spec.get("outfit", spec.get("skin", (90, 90, 90)))[:3])
        tile = Image.new("RGBA", (P, P), base + (255,))
        gradient = Image.linear_gradient("L").resize((P, P)).point(lambda v: int(v * 0.30))      # soft shade toward the bottom
        dark = Image.new("RGBA", (P, P), (0, 0, 0, 255)); dark.putalpha(gradient)
        tile = Image.alpha_composite(tile, dark); tile = Image.alpha_composite(tile, crop)
        ImageDraw.Draw(tile).rectangle((0, 0, P - 1, P - 1), outline=(20, 20, 30, 255), width=2)
        sheet.paste(tile, ((i % 8) * P, (i // 8) * P))
    return sheet
