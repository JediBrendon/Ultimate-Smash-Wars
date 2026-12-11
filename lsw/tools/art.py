"""Procedural character art for Legends Smash Wars.

Each fighter is a parameterised model (proportions, outfit, head gear, weapon) that is posed through a small
skeleton for 24 animation frames and rendered at 4x, then downsampled to a 64x64 cell with a 1px outline so it
reads as pixel art. Skins re-colour the outfit (and sometimes the blade)."""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

UNITS = 64            # design grid: one unit = one pixel of the old 64x64 art
SS = 4                # supersampling factor
HI = 2.0              # output pixels per unit: cells are 128x128, drawn smooth with cel shading; drawn on screen at the same size as before
S = int(SS * HI)      # canvas pixels per unit
CELL = int(UNITS * HI)
AX, AY = 32, 54       # feet anchor inside a cell, in design units
OUT = (18, 16, 26, 255)

FRAMES = ["idle0", "idle1", "run0", "run1", "run2", "run3", "jump", "fall",
          "windup", "strike", "recover", "shield", "dodge", "hurt", "grab", "counter",
          "recharge", "ledge", "cast", "spinA", "spinB", "lunge", "victory", "aerial",
          "windupU", "strikeU", "windupD", "strikeD", "smashW", "smashS", "usmashW", "usmashS",
          "dsmashS", "stab", "kick", "airF", "airB", "airU", "airD", "shoot",
          "shootU", "shootD", "rise", "throw", "dashA", "crouch", "land", "taunt"]
COLS, ROWS = 8, 6

# ------------------------------------------------------------------ colour helpers
def hexc(h): h = h.lstrip("#"); return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
def f2c(c): return tuple(int(round(v * 255)) for v in c[:3])
def shade(c, f): return tuple(max(0, min(255, int(v * f))) for v in c[:3])
def mix(a, b, t): return tuple(int(a[i] * (1 - t) + b[i] * t) for i in range(3))
def rgba(c, a=255): return (c[0], c[1], c[2], a)

# ------------------------------------------------------------------ poses
# angles in degrees, 0 = forward (+x), 90 = down. arm = (upper, fore), leg = (thigh, shin).
def _pose(**k):
    p = dict(lean=0, htilt=0, hx=0, hy=0, armF=(75, 45), armB=(105, 100), legF=(85, 92), legB=(95, 88),
             wang=None, whand="F", wind=0, tongue=0, bob=0)
    p.update(k); return p

def poses_for(weapon):
    shoot = weapon == "blaster"
    sp = {
        "idle0": _pose(wang=40 if not shoot else 20, wind=0),
        "idle1": _pose(wang=42 if not shoot else 22, hy=0.7, lean=1, armF=(77, 47), bob=1),
        "run0": _pose(lean=10, legF=(50, 80), legB=(125, 160), armF=(125, 100), armB=(40, 20), wang=95 if not shoot else 40, wind=6),
        "run1": _pose(lean=10, legF=(88, 92), legB=(100, 170), armF=(100, 80), armB=(80, 60), wang=75 if not shoot else 30, wind=7, hy=-0.8),
        "run2": _pose(lean=10, legF=(125, 160), legB=(50, 80), armF=(40, 20), armB=(125, 100), wang=20, wind=6),
        "run3": _pose(lean=10, legF=(100, 170), legB=(88, 92), armF=(70, 50), armB=(95, 80), wang=50 if not shoot else 25, wind=7, hy=-0.8),
        "jump": _pose(legF=(45, 110), legB=(75, 120), armF=(-20, -10), armB=(140, 160), wang=-10, wind=-4),
        "fall": _pose(legF=(70, 85), legB=(110, 100), armF=(-50, -70), armB=(200, 230), wang=-60, wind=10),
        "windup": _pose(lean=-8, legF=(60, 95), legB=(120, 100), armF=(-100, -120), armB=(150, 130), wang=-125),
        "strike": _pose(lean=14, legF=(35, 70), legB=(130, 110), armF=(5, 10), armB=(200, 220), wang=10, wind=8),
        "recover": _pose(lean=5, legF=(70, 90), legB=(110, 100), armF=(60, 40), armB=(120, 110), wang=55),
        "shield": _pose(lean=12, hy=4, legF=(50, 110), legB=(130, 80), armF=(30, -20), armB=(30, -10), wang=None),
        "dodge": _pose(lean=75, htilt=20, hy=3, legF=(10, 150), legB=(30, 160), armF=(60, 150), armB=(70, 160), wang=None),
        "hurt": _pose(lean=-25, htilt=-20, legF=(75, 110), legB=(100, 70), armF=(-60, -100), armB=(-120, -150), wang=-60, wind=-6),
        "grab": _pose(lean=8, legF=(55, 90), legB=(120, 95), armF=(0, 0), armB=(10, 10), wang=None),
        "counter": _pose(lean=5, hy=2, legF=(40, 90), legB=(140, 95), armF=(-60, -80), armB=(150, 120), wang=-80),
        "recharge": _pose(lean=2, htilt=10, hy=9, legF=(15, 165), legB=(165, 15), armF=(50, 20), armB=(130, 160), wang=None),
        "ledge": _pose(legF=(95, 100), legB=(85, 80), armF=(-80, -90), armB=(-70, -85), wang=None),
        "cast": _pose(lean=5, legF=(60, 95), legB=(120, 100), armF=(-5, -5), armB=(130, 100) if shoot else (100, 90),
                      wang=-5 if shoot else 80, whand="F" if shoot else "B"),
        "spinA": _pose(armF=(-10, -5), armB=(170, 175), wang=0, legF=(70, 95), legB=(110, 95)),
        "spinB": _pose(lean=5, armF=(0, 0), armB=(10, 5), wang=-90, legF=(60, 100), legB=(115, 100)),
        "lunge": _pose(lean=40, legF=(20, 30), legB=(160, 175), armF=(5, 5), armB=(200, 210), wang=5, wind=12),
        "victory": _pose(lean=-3, armF=(-80, -90), armB=(100, 100), wang=-88, legF=(75, 90), legB=(105, 95)),
        "aerial": _pose(lean=20, legF=(50, 120), legB=(80, 130), armF=(-30, 20), armB=(150, 140), wang=30),
        # ---- directional attacks
        "windupU": _pose(lean=-4, legF=(70, 95), legB=(110, 95), armF=(65, 30), armB=(110, 100), wang=70),
        "strikeU": _pose(lean=-8, legF=(78, 92), legB=(102, 92), armF=(-100, -105), armB=(130, 110), wang=-100, wind=-4),
        "windupD": _pose(lean=16, hy=5, legF=(45, 115), legB=(135, 65), armF=(-70, -90), armB=(120, 100), wang=-85),
        "strikeD": _pose(lean=24, hy=7, legF=(40, 118), legB=(138, 60), armF=(25, 15), armB=(160, 150), wang=22, wind=6),
        "smashW": _pose(lean=-22, legF=(55, 95), legB=(125, 100), armF=(-140, -150), armB=(160, 140), wang=-150, wind=-6),
        "smashS": _pose(lean=26, legF=(30, 72), legB=(138, 112), armF=(15, 5), armB=(200, 220), wang=8, wind=10),
        "usmashW": _pose(lean=10, hy=5, legF=(50, 115), legB=(130, 70), armF=(75, 55), armB=(120, 120), wang=105),
        "usmashS": _pose(lean=-6, legF=(85, 95), legB=(95, 92), armF=(-98, -104), armB=(-120, -125), wang=-96, wind=-6),
        "dsmashS": _pose(lean=30, hy=8, legF=(30, 120), legB=(150, 60), armF=(0, 0), armB=(180, 180), wang=0, wind=8),
        "stab": _pose(lean=22, legF=(28, 62), legB=(150, 120), armF=(3, 3), armB=(155, 170), wang=0, wind=10),
        "kick": _pose(lean=-14, legF=(2, 6), legB=(98, 92), armF=(-40, -70), armB=(140, 150), wang=-40),
        "airF": _pose(lean=12, legF=(60, 130), legB=(85, 135), armF=(0, -5), armB=(150, 140), wang=12),
        "airB": _pose(lean=-12, legF=(75, 120), legB=(105, 130), armF=(170, 178), armB=(150, 160), wang=178),
        "airU": _pose(lean=-6, legF=(75, 120), legB=(105, 125), armF=(-100, -104), armB=(-110, -115), wang=-98),
        "airD": _pose(lean=6, legF=(65, 100), legB=(115, 100), armF=(92, 95), armB=(100, 105), wang=95),
        "shoot": _pose(lean=8, legF=(60, 95), legB=(120, 100), armF=(0, 0), armB=(8, 8), wang=0, whand="F"),
        "shootU": _pose(lean=-4, legF=(70, 95), legB=(110, 100), armF=(-62, -62), armB=(-55, -55), wang=-62, whand="F"),
        "shootD": _pose(lean=8, legF=(60, 105), legB=(120, 90), armF=(40, 42), armB=(48, 50), wang=42, whand="F"),
        "rise": _pose(lean=-4, legF=(92, 96), legB=(88, 94), armF=(-82, -92), armB=(-98, -104), wang=-92),
        "throw": _pose(lean=14, legF=(50, 100), legB=(125, 100), armF=(-25, 10), armB=(120, 100), wang=-15),
        "dashA": _pose(lean=36, legF=(22, 40), legB=(165, 180), armF=(5, 5), armB=(200, 215), wang=5, wind=12),
        "crouch": _pose(lean=14, hy=7, legF=(48, 118), legB=(132, 68), armF=(45, 35), armB=(120, 110), wang=45),
        "land": _pose(lean=7, hy=3, legF=(62, 105), legB=(118, 95), armF=(60, 40), armB=(120, 110), wang=50),
        "taunt": _pose(lean=-3, legF=(75, 90), legB=(105, 95), armF=(-125, -145), armB=(100, 100), wang=-112),
    }
    return sp

# ------------------------------------------------------------------ canvas
class Cv:
    def __init__(self):
        self.body = Image.new("RGBA", (UNITS * S, UNITS * S), (0, 0, 0, 0))
        self.glow = Image.new("RGBA", (UNITS * S, UNITS * S), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.body)
        self.g = ImageDraw.Draw(self.glow)
        self.dy = 0.0

    def P(self, p): return ((AX + p[0]) * S, (AY + p[1] + self.dy) * S)

    def line(self, a, b, w, col, g=False):
        d = self.g if g else self.d
        A, B = self.P(a), self.P(b); ww = max(1, int(w * S)); r = ww / 2
        d.line([A, B], fill=rgba(col) if len(col) == 3 else col, width=ww)
        c = rgba(col) if len(col) == 3 else col
        for q in (A, B): d.ellipse([q[0] - r, q[1] - r, q[0] + r, q[1] + r], fill=c)

    def circle(self, c, r, col, g=False):
        d = self.g if g else self.d
        x, y = self.P(c); R = r * S
        d.ellipse([x - R, y - R, x + R, y + R], fill=rgba(col) if len(col) == 3 else col)

    def ellipse(self, c, rx, ry, col):
        x, y = self.P(c)
        self.d.ellipse([x - rx * S, y - ry * S, x + rx * S, y + ry * S], fill=rgba(col))

    def poly(self, pts, col, g=False):
        (self.g if g else self.d).polygon([self.P(p) for p in pts], fill=rgba(col) if len(col) == 3 else col)

    def rect(self, x0, y0, x1, y1, col):
        self.d.rectangle([*self.P((x0, y0)), *self.P((x1, y1))], fill=rgba(col))

def fk(o, a, l):
    r = math.radians(a); return (o[0] + math.cos(r) * l, o[1] + math.sin(r) * l)

# ------------------------------------------------------------------ default proportions (pixels at scale 1)
PROP = dict(leg=13.0, torso=9.5, neck=1.2, headr=4.5, arm=9.0, tw=6.6, lw=3.0, legw=3.4)

def skeleton(spec, pose):
    pr = dict(PROP); pr.update(spec.get("prop", {})); sc = spec["scale"]
    leg = pr["leg"] * sc; torso = pr["torso"] * sc; neck = pr["neck"] * sc; headr = pr["headr"] * sc; arm = pr["arm"] * sc
    hip = (pose["hx"] * sc, -leg + pose["hy"] * sc)
    lean = math.radians(pose["lean"])
    sh = (hip[0] + math.sin(lean) * torso, hip[1] - math.cos(lean) * torso)
    tilt = math.radians(pose["lean"] + pose["htilt"])
    hc = (sh[0] + math.sin(tilt) * (neck + headr), sh[1] - math.cos(tilt) * (neck + headr))
    sk = dict(pr=pr, sc=sc, hip=hip, sh=sh, head=hc, headr=headr, torso=torso)
    for side, ox in (("F", 0.9), ("B", -0.9)):
        t, s = pose["leg" + side]
        knee = fk((hip[0] + ox * 0.5, hip[1]), t, leg / 2); foot = fk(knee, s, leg / 2)
        ua, fa = pose["arm" + side]
        shp = (sh[0] + ox * 0.6, sh[1] + 0.6 * sc)
        elbow = fk(shp, ua, arm / 2); hand = fk(elbow, fa, arm / 2)
        sk.update({"knee" + side: knee, "foot" + side: foot, "shp" + side: shp, "elbow" + side: elbow, "hand" + side: hand})
    sk["dy"] = -max(sk["footF"][1], sk["footB"][1])
    return sk

# ------------------------------------------------------------------ weapons
def blade_col(spec): return spec["blade"]

def draw_saber_blade(cv, base, direction, length, col, thick=1.0):
    tip = (base[0] + math.cos(math.radians(direction)) * length, base[1] + math.sin(math.radians(direction)) * length)
    cv.line(base, tip, 5.2 * thick, rgba(col, 90), g=True)
    cv.line(base, tip, 3.0 * thick, rgba(col, 190), g=True)
    cv.line(base, tip, 1.3 * thick, (255, 255, 255, 255), g=True)

def draw_weapon(cv, spec, sk, pose):
    w = spec["weapon"]; sc = sk["sc"]
    if w == "none" or pose["wang"] is None and w != "dual":
        return
    hand = sk["hand" + pose["whand"]]; ang = pose["wang"]
    grey = (150, 150, 160)
    if w in ("saber", "dsaber"):
        a = math.radians(ang); dx, dy = math.cos(a), math.sin(a)
        cv.line((hand[0] - dx * 2.2, hand[1] - dy * 2.2), (hand[0] + dx * 1.6, hand[1] + dy * 1.6), 2.2, grey)
        L = (spec.get("blade_len", 17.0)) * (sc ** 0.5) if sc >= 1 else 17.0 * sc * 1.4
        if w == "saber":
            draw_saber_blade(cv, (hand[0] + dx * 1.6, hand[1] + dy * 1.6), ang, L, blade_col(spec))
            if spec.get("crossguard"):
                px_, py_ = -dy, dx
                b = (hand[0] + dx * 2.2, hand[1] + dy * 2.2)
                draw_saber_blade(cv, b, ang + 90, 4.5, blade_col(spec), 0.8)
                draw_saber_blade(cv, b, ang - 90, 4.5, blade_col(spec), 0.8)
        else:
            draw_saber_blade(cv, (hand[0] + dx * 1.6, hand[1] + dy * 1.6), ang, 14.0, blade_col(spec))
            draw_saber_blade(cv, (hand[0] - dx * 2.2, hand[1] - dy * 2.2), ang + 180, 14.0, blade_col(spec))
    elif w == "dual" and spec.get("arms4"):
        base = ang if ang is not None else 50
        for side, off in (("F", 0), ("B", 22)):
            draw_saber_blade(cv, sk["hand" + side], base + off, 11.0, blade_col(spec), 0.8)
    elif w == "dual":
        for side in ("F", "B"):
            h = sk["hand" + side]; e = sk["elbow" + side]
            ang2 = math.degrees(math.atan2(e[1] - h[1], e[0] - h[0]))   # reverse grip: blade runs back along the forearm
            draw_saber_blade(cv, h, ang2, 8.0 * max(0.85, sc), blade_col(spec), 0.7)
            cv.line((h[0] - math.cos(math.radians(ang2)) * 0.2, h[1]), (h[0] + math.cos(math.radians(ang2)) * 1.4, h[1] + math.sin(math.radians(ang2)) * 1.4), 2.0, grey)
    elif w == "blaster":
        a = math.radians(ang); dx, dy = math.cos(a), math.sin(a)
        tip = (hand[0] + dx * 7.5, hand[1] + dy * 7.5)
        cv.line(hand, tip, 2.4, (70, 72, 82))
        cv.line((hand[0] - dx * 1.2, hand[1] - dy * 1.2 + 1.0), (hand[0] + dx * 0.4, hand[1] + dy * 0.4 + 2.2), 1.8, (50, 50, 60))
    elif w == "spear":
        a = math.radians(ang); dx, dy = math.cos(a), math.sin(a)
        tip = (hand[0] + dx * 15, hand[1] + dy * 15)
        cv.line((hand[0] - dx * 5, hand[1] - dy * 5), tip, 1.4, (120, 84, 50))
        cv.poly([tip, (tip[0] + dx * 3 - dy * 1.3, tip[1] + dy * 3 + dx * 1.3), (tip[0] + dx * 3 + dy * 1.3, tip[1] + dy * 3 - dx * 1.3)], (210, 210, 220))

# ------------------------------------------------------------------ humanoid
def draw_head(cv, spec, sk, pose):
    hc = sk["head"]; r = sk["headr"]; sc = sk["sc"]
    skin = spec["skin"]; hair = spec.get("hair"); hs = spec.get("hairstyle", "short")
    helm = spec.get("helmet"); hstyle = spec.get("helmstyle", "dome")
    tilt = math.radians(pose["lean"] + pose["htilt"])
    up = (math.sin(tilt), -math.cos(tilt)); fw = (math.cos(tilt), math.sin(tilt))
    def at(f, u): return (hc[0] + fw[0] * f + up[0] * u, hc[1] + fw[1] * f + up[1] * u)

    # things behind the head
    if spec.get("lekku"):
        for k, off in enumerate((-0.4, 0.5)):
            tail = [at(-r * 0.7, r * 0.5), at(-r * 1.6, -r * 0.2 - off), at(-r * 1.4, -r * 1.5 - off)]
            cv.line(at(-r * 0.4, r * 0.1), tail[1], 2.4 * sc, shade(skin, 0.9))
            cv.line(tail[1], (tail[1][0] - 0.4, tail[1][1] + r * 2.8 + k * 1.5), 2.4 * sc, shade(skin, 0.9))
    if spec.get("ears") == "long":
        cv.poly([at(-r * 0.6, 0), at(-r * 2.8, -r * 1.3), at(-r * 0.4, -r * 0.9)], skin)
    if spec.get("ears") == "yoda":
        cv.poly([at(-r * 0.5, -r * 0.1), at(-r * 2.3, -r * 0.3), at(-r * 0.6, r * 0.5)], skin)
        cv.poly([at(r * 0.1, -r * 0.2), at(-r * 1.7, -r * 1.2), at(-r * 0.4, 0)], shade(skin, 1.05))
    if spec.get("ears") == "big":     # Grogu
        cv.poly([at(-r * 0.7, -r * 0.2), at(-r * 2.4, -r * 0.8), at(-r * 0.6, r * 0.5)], skin)
        cv.poly([at(-r * 0.2, -r * 0.5), at(-r * 1.6, -r * 1.9), at(r * 0.1, -r * 0.7)], skin)
    if spec.get("fins"):              # Ackbar
        cv.poly([at(-r * 0.2, -r * 0.4), at(-r * 1.7, -r * 1.0), at(-r * 1.9, r * 0.9), at(-r * 0.3, r * 0.5)], shade(skin, 0.85))
    if hs == "long" and hair:
        cv.poly([at(-r * 0.2, -r * 0.9), at(-r * 1.2, -r * 0.5), at(-r * 1.5, r * 2.8), at(-r * 0.5, r * 2.6)], hair)
    if spec.get("cape_hood"):
        cv.poly([at(-r * 1.3, r * 0.6), at(-r * 0.3, -r * 1.7), at(r * 0.9, -r * 0.7), at(r * 0.7, r * 0.9)], spec["cape_hood"])

    cv.circle(hc, r, skin)
    # lower face shade
    cv.poly([at(0, r * 0.2), at(r * 1.0, r * 0.1), at(r * 0.7, r * 0.95), at(-r * 0.2, r * 0.95)], shade(skin, 0.9))
    if spec.get("snout"):             # Greedo
        cv.poly([at(r * 0.7, -r * 0.2), at(r * 2.0, r * 0.35), at(r * 0.8, r * 0.7)], shade(skin, 1.08))
    if spec.get("jawtusks"):          # Bossk
        cv.poly([at(r * 0.6, r * 0.2), at(r * 1.5, r * 0.9), at(r * 0.5, r * 0.9)], shade(skin, 1.1))
    if spec.get("beard") and hair:
        cv.poly([at(r * 0.1, r * 0.3), at(r * 1.0, r * 0.2), at(r * 0.7, r * 1.5), at(-r * 0.2, r * 1.1)], hair)
    if spec.get("stache") and hair:
        cv.line(at(r * 0.4, r * 0.35), at(r * 1.1, r * 0.4), 1.0 * sc, hair)
    if spec.get("tattoo"):            # Maul
        for k in range(3):
            cv.line(at(-r * 0.3 + k * r * 0.45, -r * 0.9), at(-r * 0.1 + k * r * 0.45, r * 0.4), 0.7 * sc, (10, 10, 10))
    if spec.get("wrinkles"):          # Palpatine
        cv.line(at(r * 0.2, -r * 0.3), at(r * 0.9, -r * 0.2), 0.5, (90, 80, 90))
        cv.line(at(r * 0.2, r * 0.3), at(r * 0.9, r * 0.45), 0.5, (90, 80, 90))

    # head gear
    if helm:
        hr = r + 0.9
        if hstyle == "vader":
            cv.circle(hc, hr, helm)
            cv.poly([at(-hr * 0.9, r * 0.2), at(-hr * 1.35, r * 1.35), at(r * 0.6, r * 1.3), at(r * 0.9, r * 0.4)], helm)    # flared back and neck
            cv.poly([at(r * 0.1, r * 0.1), at(r * 1.0, r * 0.2), at(r * 0.8, r * 1.1), at(r * 0.1, r * 0.9)], mix(helm, (120, 120, 130), 0.3))
            cv.line(at(r * 0.45, -r * 0.4), at(r * 1.0, -r * 0.25), 1.6, (200, 40, 40))
        elif hstyle == "kylo":
            cv.circle(hc, hr, helm)
            cv.poly([at(-hr, 0), at(-hr * 1.2, r * 1.3), at(r * 0.4, r * 1.2), at(r * 0.7, r * 0.3)], helm)
            cv.line(at(r * 0.2, -r * 0.3), at(r * 1.0, -r * 0.15), 1.4, spec.get("visor") or (180, 40, 30))
            cv.line(at(r * 0.5, r * 0.4), at(r * 0.5, r * 1.1), 0.6, (110, 110, 120))
        elif hstyle in ("mando", "trooper", "boba"):
            cv.circle(hc, hr, helm)
            cv.poly([at(-hr, 0), at(-hr * 0.95, r * 1.1), at(r * 0.2, r * 1.1), at(r * 0.4, r * 0.2)], helm)
            v = spec.get("visor") or (12, 12, 18)
            cv.poly([at(r * 0.15, -r * 0.55), at(r * 1.15, -r * 0.45), at(r * 1.1, -r * 0.05), at(r * 0.2, -r * 0.1)], v)       # T-visor bar
            cv.poly([at(r * 0.55, -r * 0.1), at(r * 0.85, -r * 0.1), at(r * 0.8, r * 0.9), at(r * 0.55, r * 0.9)], v)            # T-visor stem
            if hstyle == "boba":
                cv.line(at(-hr * 0.3, -hr * 0.95), at(hr * 0.5, -hr * 1.15), 1.0, (190, 60, 40))
        elif hstyle == "slit":
            cv.circle(hc, hr, helm)
            cv.poly([at(r * 0.1, -r * 0.5), at(r * 1.2, -r * 0.4), at(r * 1.1, 0), at(r * 0.1, -r * 0.05)], spec.get("visor") or (20, 20, 24))
        elif hstyle == "grievous":
            cv.circle(hc, hr, helm)
            cv.poly([at(r * 0.4, -r * 0.5), at(r * 1.3, -r * 0.2), at(r * 0.7, r * 0.5)], (250, 200, 40))
            cv.poly([at(-hr, -r * 0.2), at(-hr * 1.5, -r * 1.3), at(-hr * 0.2, -r * 0.9)], shade(helm, 0.85))
        else:
            cv.circle(hc, hr, helm)
            cv.poly([at(r * 0.15, -r * 0.5), at(r * 1.15, -r * 0.4), at(r * 1.05, 0), at(r * 0.2, -r * 0.05)], spec.get("visor") or (14, 14, 20))
    else:
        if hair and hs != "none":
            if hs == "sleek":
                cv.poly([at(-r * 1.05, r * 0.2), at(-r * 0.7, -r * 1.15), at(r * 0.4, -r * 1.2), at(r * 1.0, -r * 0.4), at(r * 0.3, -r * 0.6), at(-r * 0.2, -r * 0.3)], hair)
            elif hs in ("short", "long", "bun", "ponytail"):
                cv.poly([at(-r * 1.05, r * 0.4), at(-r * 0.9, -r * 1.05), at(r * 0.1, -r * 1.2), at(r * 1.0, -r * 0.55), at(r * 0.2, -r * 0.55), at(-r * 0.4, -r * 0.1), at(-r * 0.7, r * 0.5)], hair)
                if hs == "bun":
                    cv.circle(at(-r * 1.1, -r * 0.4), r * 0.55, hair)
                    cv.circle(at(-r * 0.7, -r * 1.0), r * 0.5, hair)
                if hs == "ponytail":
                    cv.line(at(-r * 0.9, -r * 0.3), at(-r * 1.8, r * 1.2), 1.5, hair)
        if spec.get("hat"):
            cv.line(at(-r * 1.5, -r * 0.55), at(r * 1.7, -r * 0.5), 1.6, spec["hat"])
            cv.poly([at(-r * 0.8, -r * 0.5), at(-r * 0.7, -r * 1.7), at(r * 0.8, -r * 1.7), at(r * 0.9, -r * 0.5)], spec["hat"])
        if spec.get("hood"):
            cv.poly([at(-r * 1.4, r * 0.8), at(-r * 0.7, -r * 1.5), at(r * 0.5, -r * 1.5), at(r * 1.15, -r * 0.2), at(r * 0.6, -r * 0.05), at(-r * 0.1, -r * 0.2)], spec["hood"])
        if spec.get("horns"):
            h = spec.get("horncol", (30, 18, 18))
            for k, xx in enumerate((-0.5, 0.0, 0.5)):
                cv.poly([at(r * xx - r * 0.25, -r * 0.8), at(r * xx - r * 0.3, -r * 1.9 - k * 0.1 * r), at(r * xx + r * 0.25, -r * 0.8)], h)
        if spec.get("montrals"):
            cv.poly([at(-r * 0.3, -r * 0.8), at(-r * 0.7, -r * 1.9), at(r * 0.2, -r * 0.9)], shade(skin, 1.12))
            cv.poly([at(r * 0.2, -r * 0.85), at(r * 0.1, -r * 1.8), at(r * 0.7, -r * 0.7)], shade(skin, 1.12))
    # eye
    eye = spec.get("eye", (20, 20, 28))
    if not helm or hstyle in ("grievous",):
        e = at(r * 0.55, -r * 0.1)
        if not (hstyle == "grievous" and helm):
            cv.circle(e, max(0.55, 0.45 * sc), eye)

def draw_humanoid(cv, spec, pose):
    sk = skeleton(spec, pose); cv.dy = sk["dy"]
    sc = sk["sc"]; pr = sk["pr"]
    outfit, outfit2, boots = spec["outfit"], spec["outfit2"], spec["boots"]
    skin = spec["skin"]; style = spec.get("style", "tunic")
    fur = style == "fur"
    sleeve = style in ("robe", "armor", "coat", "fur", "dress") or spec.get("sleeves")
    hip, sh = sk["hip"], sk["sh"]
    lw, legw, tw = pr["lw"] * sc, pr["legw"] * sc, pr["tw"] * sc

    # --- cloak behind everything
    cloak = spec.get("cloak")
    if cloak:
        wind = pose["wind"] * sc
        L = spec.get("cloak_len", 0.95)
        hem_y = hip[1] + (sk["footB"][1] - hip[1]) * L
        pts = [(sh[0] - 1.5 * sc, sh[1] - 0.5), (sh[0] + 1.0 * sc, sh[1]), (hip[0] - 2.5 * sc - wind, hem_y), (hip[0] - 5.5 * sc - wind * 1.4, hem_y - 1.5)]
        cv.poly(pts, cloak)
        cv.poly([pts[0], pts[3], (pts[3][0] + 1.5, pts[3][1] - 4.0)], shade(cloak, 0.8))
    if spec.get("pack"):    # jetpack
        cv.poly([(sh[0] - 4.5 * sc, sh[1] + 0.5), (sh[0] - 1.5 * sc, sh[1]), (hip[0] - 1.0 * sc, hip[1]), (hip[0] - 4.2 * sc, hip[1] - 1)], shade(outfit, 0.65))
    if spec.get("cape_back"):
        pts = [(sh[0] - 1.0, sh[1]), (hip[0] - 4 * sc - pose["wind"] * sc, hip[1] + 7 * sc), (hip[0] - 1 * sc, hip[1] + 6 * sc)]
        cv.poly(pts, spec["cape_back"])

    sl_col = outfit if sleeve else skin
    # --- back arm
    cv.line(sk["shpB"], sk["elbowB"], lw, shade(sl_col if sleeve else skin, 0.78))
    cv.line(sk["elbowB"], sk["handB"], lw * 0.9, shade(skin if not fur else outfit, 0.78))
    cv.circle(sk["handB"], 1.35 * sc, shade(spec.get("glove", skin), 0.78))
    if spec.get("arms4"):
        for side, da in (("F", 32), ("B", -32)):
            e = fk(sk["shp" + side], pose["arm" + side][0] + da, pr["arm"] * sc / 2); h = fk(e, pose["arm" + side][1] + da, pr["arm"] * sc / 2)
            cv.line(sk["shp" + side], e, lw * 0.85, shade(skin, 0.82)); cv.line(e, h, lw * 0.8, shade(skin, 0.82))
            base_ = pose["wang"] if pose["wang"] is not None else 50
            draw_saber_blade(cv, h, base_ + (-20 if da > 0 else 40), 10.0, blade_col(spec), 0.8)
    # --- back leg
    legc = shade(outfit2, 0.78)
    cv.line((hip[0] - 0.5, hip[1]), sk["kneeB"], legw, legc)
    cv.line(sk["kneeB"], sk["footB"], legw * 0.95, legc)
    cv.line(sk["footB"], (sk["footB"][0] + 2.6 * sc, sk["footB"][1] + 0.4), legw * 0.85, shade(boots, 0.8))
    # --- torso
    tcol = outfit
    cv.line((hip[0] - 0.3, hip[1]), (sh[0] - 0.2, sh[1] + 0.3), tw, shade(tcol, 0.92))
    cv.line((hip[0] + 0.9 * sc, hip[1] - 0.3), (sh[0] + 0.9 * sc, sh[1] + 0.8), tw * 0.5, tcol)
    if style == "armor":
        mid = ((hip[0] + sh[0]) / 2, (hip[1] + sh[1]) / 2)
        cv.line((mid[0] + 1.3 * sc, mid[1] - 2.5 * sc), (mid[0] + 1.3 * sc, mid[1] + 2.0 * sc), tw * 0.35, mix(tcol, (255, 255, 255), 0.28))
        cv.line((hip[0] - 0.5, hip[1] + 0.2), (hip[0] + 1.7 * sc, hip[1] + 0.2), tw * 0.9, shade(outfit2, 1.05))
    if spec.get("vest"):
        cv.line((hip[0] + 1.0 * sc, hip[1] - 1), (sh[0] + 1.0 * sc, sh[1] + 1), tw * 0.55, spec["vest"])
    if spec.get("chest"):      # Vader control box
        mid = ((hip[0] + sh[0]) / 2 + 1.5 * sc, (hip[1] + sh[1]) / 2 - 0.8 * sc)
        cv.rect(mid[0] - 1.6, mid[1] - 1.4, mid[0] + 1.6, mid[1] + 1.4, (60, 60, 70))
        cv.circle((mid[0] - 0.6, mid[1]), 0.5, (230, 40, 40)); cv.circle((mid[0] + 0.7, mid[1]), 0.5, (50, 120, 230))
    if spec.get("bandolier"):
        cv.line((sh[0] - 1.8 * sc, sh[1] + 0.4), (hip[0] + 1.8 * sc, hip[1] - 0.6), 1.5 * sc, spec["bandolier"])
    belt = spec.get("belt")
    if belt:
        cv.line((hip[0] - 3 * sc, hip[1] - 0.3), (hip[0] + 3.2 * sc, hip[1] - 0.3), 1.6 * sc, belt)
    # --- skirt / robe / dress / coat
    skirt = spec.get("skirt")
    if skirt:
        L = {"tunic": 0.34, "robe": 0.62, "coat": 0.7, "dress": 0.97}[skirt]
        hem = hip[1] + (max(sk["footF"][1], sk["footB"][1]) - hip[1]) * L
        fl = {"tunic": 1.3, "robe": 1.9, "coat": 1.6, "dress": 2.4}[skirt] * sc
        sx = pose["wind"] * 0.35 * sc
        cv.poly([(hip[0] - 3.1 * sc, hip[1] - 0.8), (hip[0] + 3.2 * sc, hip[1] - 0.8), (hip[0] + 3.4 * sc + fl, hem), (hip[0] - 3.6 * sc - fl - sx, hem)], spec.get("skirtcol", outfit))
        cv.line((hip[0] - 3.6 * sc - fl - sx, hem), (hip[0] + 3.4 * sc + fl, hem), 0.8, shade(spec.get("skirtcol", outfit), 0.7))
    # --- front leg
    legc = outfit2
    cv.line((hip[0] + 0.5, hip[1]), sk["kneeF"], legw, legc)
    cv.line(sk["kneeF"], sk["footF"], legw * 0.95, legc)
    if style == "armor":
        cv.circle(sk["kneeF"], legw * 0.62, mix(outfit2, (255, 255, 255), 0.2))
    cv.line(sk["footF"], (sk["footF"][0] + 2.8 * sc, sk["footF"][1] + 0.4), legw * 0.9, boots)
    # --- head
    cv.line(sh, sk["head"], 2.4 * sc, skin if not spec.get("helmet") else shade(outfit, 0.8))
    draw_head(cv, spec, sk, pose)
    # --- front arm
    cv.line(sk["shpF"], sk["elbowF"], lw, sl_col)
    if style == "armor":
        cv.circle(sk["shpF"], lw * 0.85, mix(outfit, (255, 255, 255), 0.22))
    cv.line(sk["elbowF"], sk["handF"], lw * 0.9, skin if not (fur or style == "armor") else (outfit if fur else mix(outfit, (255, 255, 255), 0.1)))
    cv.circle(sk["handF"], 1.4 * sc, spec.get("glove", skin))
    # --- weapon
    draw_weapon(cv, spec, sk, pose)
    return sk

# ------------------------------------------------------------------ non-humanoid bodies
def draw_droid(cv, spec, pose):       # R2-D2
    sc = spec["scale"]; lean = pose["lean"] * 0.25
    cv.dy = 0.0
    body = spec["outfit"]; blue = spec["accent"]
    bob = pose["hy"] * 0.5
    run = 1 if pose["legF"][0] in (50, 125) else 0
    def L(a, b): return (a, b)
    base_y = -3.5 * sc
    # legs
    for dx, ang in ((-5.0, pose["legB"][0] - 90), (5.0, pose["legF"][0] - 90)):
        cv.line((dx * 0.55 * sc, base_y - 8 * sc), (dx * sc + ang * 0.06, base_y), 2.6 * sc, shade(body, 0.8))
        cv.line((dx * sc + ang * 0.06 - 1.8 * sc, base_y), (dx * sc + ang * 0.06 + 2.2 * sc, base_y), 2.4 * sc, shade(body, 0.7))
    cv.line((0, base_y - 1), (0, base_y), 2.6, shade(body, 0.7))
    tilt = math.radians(lean)
    cx, cy = math.sin(tilt) * 8 * sc, base_y - 12 * sc + bob
    cv.poly([(cx - 5.2 * sc, cy + 8 * sc), (cx + 5.2 * sc, cy + 8 * sc), (cx + 5.0 * sc, cy - 6 * sc), (cx - 5.0 * sc, cy - 6 * sc)], body)
    cv.poly([(cx - 5.2 * sc, cy + 2 * sc), (cx + 5.2 * sc, cy + 2 * sc), (cx + 5.2 * sc, cy + 4.2 * sc), (cx - 5.2 * sc, cy + 4.2 * sc)], blue)
    cv.poly([(cx + 1 * sc, cy - 4 * sc), (cx + 4 * sc, cy - 4 * sc), (cx + 4 * sc, cy - 0.5 * sc), (cx + 1 * sc, cy - 0.5 * sc)], shade(blue, 0.8))
    # dome
    cv.circle((cx, cy - 6 * sc), 5.2 * sc, body)
    cv.poly([(cx - 5.2 * sc, cy - 6 * sc), (cx + 5.2 * sc, cy - 6 * sc), (cx + 5.2 * sc, cy - 2 * sc), (cx - 5.2 * sc, cy - 2 * sc)], body)
    cv.circle((cx + 2.2 * sc, cy - 7.2 * sc), 1.5 * sc, (20, 20, 28))
    cv.circle((cx + 2.2 * sc, cy - 7.2 * sc), 0.7 * sc, (220, 60, 50))
    cv.line((cx - 3 * sc, cy - 9 * sc), (cx - 3 * sc, cy - 12 * sc), 1.1 * sc, shade(body, 0.7))
    if pose["wang"] is not None:      # zapper arm
        a = math.radians(pose["wang"])
        h = (cx + 4 * sc + math.cos(a) * 8 * sc, cy + 0 + math.sin(a) * 8 * sc)
        cv.line((cx + 4 * sc, cy), h, 1.6 * sc, (150, 150, 160))
        cv.circle(h, 1.2 * sc, (255, 240, 120))
    if pose["hy"] >= 8:
        cv.dy = 0

def draw_hutt(cv, spec, pose):        # Jabba (drawn at a fixed pixel size; hurtbox is 26x51 px)
    col = spec["outfit"]; bob = pose["hy"] * 0.35
    lean = pose["lean"] * 0.12
    cv.dy = 0.0
    belly = mix(col, (235, 225, 160), 0.4)
    # tail
    cv.poly([(-12, -2), (-29, 0), (-15, -14)], shade(col, 0.85))
    # body
    cv.ellipse((-1, -15 + bob), 17, 14, col)
    cv.ellipse((3, -11 + bob), 13, 9, belly)
    for k in range(4):
        cv.line((-12 + k * 5, -26 + bob), (-12 + k * 5, -14 + bob), 0.8, shade(col, 0.78))
    # arm
    cv.line((6, -17 + bob), (14 + lean, -12 + bob), 3.2, shade(col, 0.95))
    cv.circle((15 + lean, -12 + bob), 2.0, shade(col, 1.05))
    # head
    hx, hy = 9 + lean, -31 + bob
    cv.ellipse((hx, hy), 11, 8.5, col)
    cv.ellipse((hx + 1, hy + 7), 9, 4.5, shade(col, 0.92))                        # chin flab
    cv.poly([(hx - 2, hy + 2), (hx + 10.5, hy + 2.5), (hx + 10, hy + 4.8), (hx - 1, hy + 5)], (70, 34, 28))   # wide mouth
    cv.circle((hx + 3.5, hy - 5.5), 3.1, col); cv.circle((hx - 3, hy - 6), 2.7, col)                         # eye bumps
    cv.circle((hx + 4.2, hy - 5.5), 1.9, (235, 200, 40)); cv.circle((hx + 4.9, hy - 5.5), 0.8, (20, 10, 10))
    cv.circle((hx - 2.5, hy - 6), 1.7, (235, 200, 40)); cv.circle((hx - 1.9, hy - 6), 0.7, (20, 10, 10))
    cv.poly([(hx - 9, hy - 3), (hx - 12, hy - 9), (hx - 4, hy - 7)], shade(col, 0.88))
    if pose["wang"] is not None:
        L_ = 11 if pose["wang"] >= 0 else 5
        tip = (hx + 8 + L_, hy + 3.5 + math.sin(math.radians(pose["wang"])) * 2)
        cv.line((hx + 8, hy + 3.5), tip, 3.0, (210, 90, 100))
        cv.circle(tip, 2.4, (225, 110, 120))

# ------------------------------------------------------------------ finishing
def _volume_light(arr):
    """Rounded-volume lighting from the silhouette: a blurred alpha acts as a height field, the surface normal is lit from the
    upper left, the result is banded into soft cel steps, and the lit/shadowed rims get a thin highlight/shade."""
    from scipy.ndimage import gaussian_filter, shift as nd_shift
    a = arr[..., 3] / 255.0
    hgt = gaussian_filter(a, S * 2.2) * 1.0 + gaussian_filter(a, S * 0.9) * 0.9
    gy, gx = np.gradient(hgt)
    k = S * 5.0
    nx, ny = -gx * k, -gy * k
    nz = np.ones_like(nx); ln = np.sqrt(nx * nx + ny * ny + nz * nz)
    L = np.array([-0.55, -0.62, 0.56]); L /= np.linalg.norm(L)
    lam = (nx * L[0] + ny * L[1] + nz * L[2]) / ln                      # ~0.56 on flat ground, 1 facing the light
    lam = np.clip((lam - 0.2) / 0.8, 0, 1)
    steps = 5.0
    band = np.floor(lam * steps) / steps
    frac = lam * steps - np.floor(lam * steps)
    soft = band + np.clip((frac - 0.78) / 0.22, 0, 1) / steps             # hard cel steps, softened only at the very edge of a step
    f = 0.70 + 0.62 * soft
    out = arr.copy()
    out[..., :3] = np.clip(out[..., :3] * f[..., None], 0, 255)
    d = S * 0.75
    up_left = a * (1 - np.clip(nd_shift(a, (d, d), order=1), 0, 1))        # edge facing the light
    low_right = a * (1 - np.clip(nd_shift(a, (-d, -d), order=1), 0, 1))    # edge facing away
    out[..., :3] = np.clip(out[..., :3] + 70 * up_left[..., None] * (out[..., 3:4] > 0), 0, 255)
    out[..., :3] = np.clip(out[..., :3] * (1 - 0.30 * low_right[..., None]), 0, 255)
    return out

def finalize_hi(cv):
    """Full-resolution sprite: volume cel-shading, a smooth dark outline and the glow layer (still UNITS*S px square)."""
    body = cv.body
    arr = np.array(body).astype(np.float32)
    h = arr.shape[0]
    ys = np.linspace(0, 1, h, dtype=np.float32)[:, None]
    light = 1.06 - 0.16 * np.clip((ys - 0.25) / 0.6, 0, 1)             # a little darker toward the feet
    arr[..., :3] = np.clip(arr[..., :3] * light[..., None], 0, 255)
    arr = _volume_light(arr)
    sprite = Image.fromarray(arr.astype(np.uint8), "RGBA")
    alpha = sprite.getchannel("A")
    r = int(S * 0.55) | 1                                                # ~0.55 unit outline, kept odd for MaxFilter
    halo = alpha.filter(ImageFilter.MaxFilter(r * 2 + 1)).filter(ImageFilter.GaussianBlur(S * 0.18))
    outline = Image.new("RGBA", body.size, OUT[:3] + (0,)); outline.putalpha(halo.point(lambda v: min(255, int(v * 1.25))))
    out = Image.alpha_composite(outline, sprite)
    return Image.alpha_composite(out, cv.glow)

def finalize(cv):
    hi = finalize_hi(cv)
    return hi.convert("RGBa").resize((CELL, CELL), Image.LANCZOS).convert("RGBA")

def render_frame(spec, name, poses):
    cv = Cv(); pose = poses[name]
    body = spec.get("body", "humanoid")
    if body == "droid": draw_droid(cv, spec, pose)
    elif body == "hutt": draw_hutt(cv, spec, pose)
    else: draw_humanoid(cv, spec, pose)
    return finalize(cv)

def render_sheet(spec):
    poses = poses_for(spec["weapon"])
    if spec.get("body") == "hutt":
        for n in ("strike", "cast", "grab"):
            poses[n] = dict(poses[n], wang=20)
        for n in ("windup",): poses[n] = dict(poses[n], wang=-40)
        for n in FRAMES:
            if n not in ("strike", "cast", "grab", "windup"): poses[n] = dict(poses[n], wang=None)
    sheet = Image.new("RGBA", (COLS * CELL, ROWS * CELL), (0, 0, 0, 0))
    for i, n in enumerate(FRAMES):
        sheet.paste(render_frame(spec, n, poses), ((i % COLS) * CELL, (i // COLS) * CELL))
    return sheet
