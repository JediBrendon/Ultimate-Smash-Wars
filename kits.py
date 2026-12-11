"""Full movesets for all 40 fighters.

A kit is 17 attacks: jab, forward/up/down tilt, forward/up/down smash, dash attack, five aerials, four specials.
Normals come from a weapon "style" (saber, dual blades, blaster, brawler, heavy ...) scaled by the fighter's own speed / power /
reach and then patched with signature changes; the four specials are written by hand for every fighter.
Run by gen_data.py, which turns KITS into source/moves_gen.c."""

SLOTS = ["jab", "ftilt", "utilt", "dtilt", "fsmash", "usmash", "dsmash", "dash", "nair", "fair", "bair", "uair", "dair",
         "nspec", "sspec", "uspec", "dspec", "nspec2", "sspec2", "uspec2", "dspec2"]
POSES = ["PO_NONE", "PO_JAB", "PO_SIDE", "PO_UP", "PO_DOWN", "PO_SMASH", "PO_STAB", "PO_KICK", "PO_SPIN", "PO_CAST", "PO_SHOOT",
         "PO_SHOOTU", "PO_SHOOTD", "PO_AIRF", "PO_AIRB", "PO_AIRU", "PO_AIRD", "PO_RISE", "PO_DASH", "PO_THROW", "PO_USMASH", "PO_DSMASH"]
FX = {"none": 0, "flame": 1, "lightning": 2, "zap": 3}
BUFF = {"none": 0, "speed": 1, "power": 2, "armor": 3}

# ------------------------------------------------------------------ attack record
def atk(su, ac, el, dmg, base, scale, ang, box, pose="PO_NONE", **kw):
    d = dict(startup=su, active=ac, endlag=el, damage=dmg, base=base, scale=scale, angle=ang,
             offx=box[0], offy=box[1], w=box[2], h=box[3], pose=pose)
    d.update(kw)
    return d

# slot -> (startup, active, endlag, dmg, base, scale, angle, (offx, offy, w, h), pose)
BASE = {
    "jab":    (3, 3, 8,   3,  30, .40,  20, (40,  0, 40, 30), "PO_JAB"),
    "ftilt":  (8, 4, 14,  7,  40, .80,  38, (52,  0, 60, 36), "PO_SIDE"),
    "utilt":  (7, 4, 14,  6,  40, .80,  88, (8, -44, 56, 50), "PO_UP"),
    "dtilt":  (6, 3, 12,  5,  30, .50,  68, (48, 24, 64, 22), "PO_DOWN"),
    "fsmash": (18, 4, 26, 15, 55, 1.00, 40, (54,  0, 76, 60), "PO_SMASH"),
    "usmash": (15, 5, 26, 14, 55, 1.00, 88, (6, -52, 70, 62), "PO_USMASH"),
    "dsmash": (14, 6, 28, 13, 50, .90,  30, (0,  16, 130, 34), "PO_DSMASH"),
    "dash":   (6, 8, 18,  8,  40, .80,  35, (46,  0, 70, 40), "PO_DASH"),
    "nair":   (5, 10, 10, 6,  40, .70,  45, (0,   0, 80, 70), "PO_SPIN"),
    "fair":   (9, 5, 16,  9,  45, .85,  38, (48,  0, 64, 50), "PO_AIRF"),
    "bair":   (8, 5, 14,  10, 50, .90, 140, (-48, 0, 60, 46), "PO_AIRB"),
    "uair":   (6, 6, 14,  7,  40, .75,  85, (0, -46, 70, 50), "PO_AIRU"),
    "dair":   (12, 6, 20, 10, 45, .80, -75, (0,  38, 44, 60), "PO_AIRD"),
}
NAMES = {"jab": "Jab", "ftilt": "Forward Tilt", "utilt": "Up Tilt", "dtilt": "Down Tilt", "fsmash": "Forward Smash", "usmash": "Up Smash",
         "dsmash": "Down Smash", "dash": "Dash Attack", "nair": "Neutral Air", "fair": "Forward Air", "bair": "Back Air", "uair": "Up Air", "dair": "Down Air"}


def proj_patch(dmg, speed, w, h, col, life=50, pang=0.0, grav=0.0, **kw):
    """pang = direction the projectile flies (degrees, +up); angle (kw) = knockback launch angle."""
    d = dict(has_proj=1, p_speed=speed, p_life=life, p_w=w, p_h=h, p_r=col[0], p_g=col[1], p_b=col[2], p_angle=pang, p_grav=grav,
             damage=dmg, offx=0, offy=0, w=1, h=1)
    d.update(kw); return d

# ------------------------------------------------------------------ style tables: patches applied on BASE (after scaling)
def S_saber(blade=True):
    return dict(blade=blade, chain3=True)
STYLES = {}

def style_patch(style, slot, d):
    """Return a patch for one normal slot of a style."""
    p = {}
    if style in ("saber", "dsaber", "dual", "staff"):
        p["blade"] = 1
    if style == "dsaber":
        if slot in ("ftilt", "utilt", "dtilt", "nair", "uair", "fair", "bair"): p["w"] = d["w"] * 1.25
        if slot == "ftilt": p["offx"] = 20; p["w"] = 140; p["pose"] = "PO_SIDE"
        if slot == "bair": p["w"] = 90
        if slot == "dtilt": p["w"] = 130; p["offx"] = 0
    if style == "dual":
        if slot in ("ftilt", "nair", "dsmash", "uair"): p.update(rehit=5, damage=d["damage"] * 0.55, active=d["active"] + 6, scale=d["scale"] * 0.7)
        if slot in ("fsmash", "usmash"): p.update(rehit=7, damage=d["damage"] * 0.6, active=d["active"] + 10)
    if style == "staff":
        if slot in ("ftilt", "fsmash", "dash", "fair", "jab"): p["w"] = d["w"] * 1.4; p["offx"] = d["offx"] * 1.3
        if slot in ("fsmash", "ftilt"): p["pose"] = "PO_STAB"
    if style == "gun":
        sp, col = (900, (150, 220, 255))
        if slot == "jab": p.update(damage=3, w=34, offx=34)
        if slot == "ftilt": p = proj_patch(4.5, 1000, 22, 5, col, life=34, base=14, scale=.2, angle=10, startup=6, endlag=12, pose="PO_SHOOT")
        if slot == "utilt": p = proj_patch(4.5, 950, 14, 14, col, life=34, pang=78, angle=80, base=14, scale=.2, startup=7, endlag=13, pose="PO_SHOOTU")
        if slot == "dtilt": p = proj_patch(4, 900, 20, 6, col, life=30, pang=-22, base=10, scale=.1, angle=60, startup=6, endlag=11, pose="PO_SHOOTD")
        if slot == "fsmash": p = proj_patch(14, 1100, 40, 12, (255, 170, 80), life=60, base=45, scale=.9, angle=35, startup=22, endlag=28, pose="PO_SHOOT", pierce=1)
        if slot == "usmash": p = proj_patch(12, 900, 26, 26, (255, 170, 80), life=50, pang=80, angle=85, base=45, scale=.9, startup=20, endlag=28, pose="PO_SHOOTU")
        if slot == "dsmash": p.update(w=150, damage=12)
        if slot == "fair": p = proj_patch(6, 900, 20, 6, col, life=34, base=20, scale=.3, angle=30, startup=9, endlag=14, pose="PO_SHOOT")
        if slot == "uair": p = proj_patch(5, 900, 14, 14, col, life=34, pang=75, angle=80, base=18, scale=.3, startup=8, endlag=14, pose="PO_SHOOTU")
        if slot == "dair": p = proj_patch(8, 900, 14, 20, col, life=30, pang=-70, angle=-80, base=25, scale=.4, startup=11, endlag=18, pose="PO_SHOOTD")
        if slot == "bair": p = dict(pose="PO_KICK", w=54, damage=9)
        if slot == "nair": p = dict(pose="PO_KICK")
    if style == "brawler":
        if slot in ("jab", "dash"): p["pose"] = "PO_JAB" if slot == "jab" else "PO_DASH"
        if slot in ("ftilt", "bair", "dair"): p["pose"] = "PO_KICK"
    if style == "droid":
        if slot in ("ftilt", "utilt", "dtilt", "fair", "uair", "dair"): p["fx"] = 3
    return p


def make_normals(style, spd=1.0, pw=1.0, rng=1.0, sig=None, chain=0, armor=(), spin_nair=True):
    out = {}
    sig = sig or {}
    for slot, (su, ac, el, dmg, base, scale, ang, box, pose) in BASE.items():
        d = atk(max(2, round(su * spd)), ac, max(5, round(el * spd)), dmg * pw, base * (0.7 + 0.3 * pw), scale * (0.85 + 0.15 * pw), ang,
                (box[0] * rng, box[1], box[2] * rng, box[3]), pose)
        d.update(style_patch(style, slot, d))
        if slot in armor: d["armor"] = 1
        out[slot] = d
    # jab chain: jab -> jab2 -> jab3 (re-press attack)
    if chain:
        j = out["jab"]
        j2 = dict(j, damage=j["damage"] * 1.0, startup=2, endlag=j["endlag"] - 1, angle=25, name="Jab 2")
        j3 = dict(j, damage=j["damage"] * 2.2, startup=3, active=4, endlag=j["endlag"] + 6, angle=42, base=j["base"] + 16, scale=j["scale"] * 1.6, w=j["w"] * 1.25, name="Jab Finisher")
        if chain >= 3:
            out["jab"]["_chain"] = [j2, j3]
        else:
            out["jab"]["_chain"] = [dict(j3, name="Jab Finisher", startup=3)]
    for slot, patch in sig.items():
        out[slot].update(patch)
    return out

# ------------------------------------------------------------------ special builders
COL = dict(blue=(120, 180, 255), red=(255, 70, 50), green=(90, 255, 110), orange=(255, 160, 60), yellow=(255, 230, 90), white=(235, 240, 255),
           purple=(190, 110, 255), cyan=(120, 255, 240))

def S(name, **kw):
    d = dict(name=name); d.update(kw); return d

def shot(name, dmg=7, speed=900, w=22, h=6, col="blue", su=8, el=14, life=55, force=10, ang=14, base=25, scale=.4, pose="PO_SHOOT", pang=0.0, grav=0.0, **kw):
    d = proj_patch(dmg, speed, w, h, COL[col] if isinstance(col, str) else col, life=life, pang=pang, grav=grav, base=base, scale=scale, angle=ang, startup=su, active=1,
                   endlag=el, force=force, pose=pose)
    d.update(kw); return S(name, **d)

def burst(name, dmg=2, n=4, gap=4, speed=1000, col="blue", su=8, el=18, force=14, spread=4, **kw):   # repeating volley
    return shot(name, dmg=dmg, speed=speed, w=18, h=5, col=col, su=su, el=el, force=force, base=8, scale=.1, ang=12, active=gap * n, repeat=gap, spread=spread, **kw)

def fan(name, dmg=5, count=3, fanang=14, speed=900, col="orange", su=10, el=22, force=18, **kw):
    return shot(name, dmg=dmg, speed=speed, w=20, h=7, col=col, su=su, el=el, force=force, p_count=count, p_fan=fanang, base=18, scale=.3, **kw)

def lob(name, dmg=12, vx=420, vy=-320, grav=900, col="orange", su=12, el=22, force=18, size=18, life=120, mine_boom=0, **kw):
    d = proj_patch(dmg, vx, size, size, COL[col], life=life, base=50, scale=.9, angle=65, grav=grav, startup=su, active=1, endlag=el,
                   force=force, pose="PO_THROW", p_vy=vy, p_boom=1); d.update(kw); return S(name, **d)

def mine(name, dmg=12, su=10, el=22, force=20, col="red", life=480, **kw):
    d = proj_patch(dmg, 120, 22, 14, COL[col], life=life, base=50, scale=.9, angle=70, grav=1200, startup=su, active=1, endlag=el,
                   force=force, pose="PO_DOWN", mine=1, p_boom=1); d.update(kw); return S(name, **d)

def boomer(name, dmg=8, speed=620, col="green", su=10, el=18, force=12, life=70, size=26, blade=0, **kw):
    d = proj_patch(dmg, speed, size, size, COL[col] if isinstance(col, str) else col, life=life, base=35, scale=.7, angle=40, startup=su, active=1, endlag=el,
                   force=force, pose="PO_THROW", boomerang=1, pierce=1); d.update(kw); return S(name, **d)

def melee(name, dmg, su, ac, el, box, ang=40, base=40, scale=.9, pose="PO_SIDE", **kw):
    return S(name, **atk(su, ac, el, dmg, base, scale, ang, box, pose, **kw))

def dash(name, dmg=9, su=7, ac=10, el=20, lunge=520, box=(40, 0, 70, 42), ang=38, base=40, scale=.9, force=12, **kw):
    kw.setdefault("pose", "PO_DASH")
    return melee(name, dmg, su, ac, el, box, ang=ang, base=base, scale=scale, lunge=lunge, force=force, **kw)

def rise(name, h=680, inv=10, dmg=6, su=6, ac=10, el=26, force=0, box=(0, -30, 60, 80), pose="PO_RISE", ang=82, **kw):
    return melee(name, dmg, su, ac, el, box, ang=ang, base=35, scale=.6, pose=pose, rise=h, inv=inv, recovery=1, force=force, **kw)

def lunge_up(name, h=560, fwd=340, inv=8, dmg=6, **kw):          # diagonal recovery
    return rise(name, h=h, inv=inv, dmg=dmg, lunge=fwd, **kw)

def push(name, dmg=8, force=22, su=14, el=20, box=(64, 0, 78, 44), ang=35, base=40, scale=.9, **kw):
    return melee(name, dmg, su, 4, el, box, ang=ang, base=base, scale=scale, pose="PO_CAST", reflect=1, force=force, **kw)

def pull(name, dmg=4, force=18, su=13, el=22, box=(84, 0, 130, 40), **kw):
    return melee(name, dmg, su, 4, el, box, ang=170, base=30, scale=.2, pose="PO_CAST", force=force, **kw)

def stunner(name, ticks=45, su=14, el=24, force=25, box=(70, 0, 80, 40), **kw):
    return melee(name, 0, su, 3, el, box, pose="PO_CAST", force=force, stun=ticks, **kw)

def lightning(name, dmg=1.8, su=12, ac=26, el=20, force=30, box=(100, 0, 180, 34), **kw):
    return melee(name, dmg, su, ac, el, box, ang=25, base=6, scale=.1, pose="PO_CAST", force=force, rehit=4, fx=2, **kw)

def flame(name, dmg=1.6, su=8, ac=22, el=14, force=25, box=(55, 0, 90, 40), **kw):
    return melee(name, dmg, su, ac, el, box, ang=20, base=8, scale=.1, pose="PO_CAST", force=force, rehit=4, fx=1, **kw)

def spin(name, dmg=2.5, su=6, ac=20, el=16, force=15, box=(0, 0, 120, 60), **kw):
    return melee(name, dmg, su, ac, el, box, ang=65, base=12, scale=.15, pose="PO_SPIN", force=force, rehit=5, spin=1, **kw)

def grabcmd(name, su=10, el=26, box=(70, 0, 100, 36), choke=0, force=0, **kw):
    return S(name, **atk(su, 3, el, 0, 0, 0, 0, box, "PO_CAST", grab=1, choke=choke, force=force, **kw))

def counter(name="Counter"):
    return S(name, special_kind=2, startup=1, active=1, endlag=1, pose="PO_NONE")

def meditate(name="Meditate"):
    return S(name, special_kind=1, startup=1, active=1, endlag=1, pose="PO_NONE")

def buff(name, kind="power", frames=360, force=30, su=10, el=18, **kw):
    return S(name, **atk(su, 1, el, 0, 0, 0, 0, (0, 0, 1, 1), "PO_CAST", nohit=1, force=force, buff_kind=BUFF[kind], buff_frames=frames, **kw))

def tele(name, dx=260, dy=-120, inv=14, su=8, el=20, force=12, **kw):
    return S(name, **atk(su, 1, el, 0, 0, 0, 0, (0, 0, 1, 1), "PO_CAST", nohit=1, tele_x=dx, tele_y=dy, inv=inv, force=force, recovery=1 if dy < 0 else 0, **kw))

def heal(name, amount=10, force=35, su=10, el=20, **kw):
    return S(name, **atk(su, 1, el, 0, 0, 0, 0, (0, 0, 1, 1), "PO_CAST", nohit=1, heal=amount, force=force, **kw))

def drain(name, radius=230, force=25, su=10, el=24, **kw):
    return S(name, **atk(su, 1, el, 0, 0, 0, 0, (0, 0, 1, 1), "PO_CAST", nohit=1, drain=radius, force=force, **kw))

def roar(name, ticks=30, force=22, su=10, el=22, box=(0, 0, 160, 80), **kw):
    return melee(name, 0, su, 3, el, box, pose="PO_CAST", force=force, stun=ticks, **kw)

def slam(name, dmg=15, su=20, ac=4, el=28, box=(50, 0, 70, 60), force=15, armor=1, ang=45, base=55, scale=1.1, **kw):
    return melee(name, dmg, su, ac, el, box, ang=ang, base=base, scale=scale, pose="PO_SMASH", armor=armor, force=force, **kw)

def gamble(name, force=10, su=10, el=16, **kw):
    return S(name, **atk(su, 1, el, 0, 0, 0, 0, (0, 0, 1, 1), "PO_CAST", nohit=1, gamble=1, force=force, **kw))

def wild(name, su=8, ac=6, el=14, box=(50, 0, 70, 60), force=0, **kw):
    return melee(name, 8, su, ac, el, box, ang=45, base=35, scale=.8, pose="PO_SIDE", random_dmg=1, force=force, **kw)

# ------------------------------------------------------------------ the roster
# style, spd (<1 faster), pw (damage), rng (reach), chain, armor, sig (normals patches), specials [neutral, side, up, down]
KITS = {}
def K(cid, style, spec, spd=1.0, pw=1.0, rng=1.0, chain=3, armor=(), sig=None):
    KITS[cid] = dict(style=style, spd=spd, pw=pw, rng=rng, chain=chain, armor=armor, sig=sig or {}, spec=spec)

K("luke", "saber", [push("Force Push", force=25), boomer("Saber Throw", col=(60, 255, 90), dmg=9, force=18),
                     rise("Force Leap", h=700, inv=8), meditate()])
K("vader", "saber", [grabcmd("Force Choke", choke=1, force=15), slam("Saber Slam", force=15),
                      rise("Dark Ascent", h=560, inv=6, dmg=9, force=10), buff("Dark Rage", "power", frames=420, force=35)],
  spd=1.25, pw=1.35, rng=1.1, chain=2, armor=("fsmash", "usmash", "dsmash"),
  sig={"fsmash": dict(damage=19, startup=22, endlag=30), "dair": dict(damage=14, startup=14)})
K("yoda", "saber", [S("Force Lift", **atk(14, 4, 22, 6, 30, .5, 90, (70, -10, 70, 80), "PO_CAST", force=18, lift_target=1)),
                     push("Force Push", dmg=6, force=20, su=11, el=16), rise("Force Leap", h=860, inv=12, dmg=5, su=5),
                     counter("Deflect")],
  spd=0.7, pw=0.7, rng=0.7, chain=3,
  sig={"nair": dict(rehit=4, active=14, damage=2.2, scale=.35, angle=70), "uair": dict(rehit=4, active=10, damage=2, scale=.3)})
K("han", "gun", [shot("Blaster", dmg=7, force=10), shot("Quick Draw", dmg=5, speed=1300, su=4, el=12, col="cyan", force=12, w=16),
                  lunge_up("Blast Hop", h=520, fwd=260, dmg=0, pose="PO_SHOOTD"), lob("Thermal Detonator", dmg=14, force=24)],
  spd=0.95, pw=0.9, rng=0.9, chain=2)
K("boba", "gun", [flame("Flamethrower", force=25), shot("Rocket Dart", dmg=9, speed=520, w=30, h=10, col="red", su=16, el=24, force=25, base=50, scale=.8),
                   rise("Jetpack Burst", h=640, inv=0, dmg=4, force=0, box=(0, 30, 50, 50), pose="PO_RISE"),
                   grabcmd("Wrist Cable", box=(120, 0, 170, 30), su=14, el=28, force=0)],
  spd=1.05, pw=1.0, rng=1.0)
K("chewbacca", "brawler", [shot("Bowcaster", dmg=11, speed=700, w=26, h=10, col="orange", su=14, el=20, force=25, base=45, scale=.8),
                            dash("Wookiee Charge", dmg=12, lunge=480, armor=1, force=18, su=10, ac=14), rise("Treetop Leap", h=620, inv=4, dmg=7, force=0, box=(20, -20, 70, 70)),
                            roar("Wookiee Roar", ticks=32, force=28)],
  spd=1.15, pw=1.3, rng=1.1, chain=2, armor=("fsmash",))
K("clone", "gun", [burst("DC-15 Burst", dmg=2.2, n=4, gap=4, force=16), lob("Thermal Grenade", dmg=12, force=20),
                    rise("Jetpack Hop", h=600, inv=0, dmg=3, force=0, box=(0, 30, 50, 50)), buff("Combat Stim", "speed", frames=420, force=28)],
  spd=1.0, pw=0.95, chain=2)
K("maul", "dsaber", [spin("Double Saber Spin", dmg=2.5, ac=22, force=15), dash("Force Dash Slash", dmg=9, force=14),
                      rise("Force Leap Spin", h=660, inv=8, dmg=6, box=(0, -10, 120, 90), rehit=5), melee("Sweeping Gale", 8, 10, 8, 20, (0, 14, 150, 30), ang=75, pose="PO_DSMASH", force=10)],
  spd=0.85, pw=0.95, rng=1.1, chain=2)
K("obiwan", "saber", [push("Force Push", force=22), dash("Soresu Lunge", dmg=8, lunge=620, pose="PO_STAB", box=(54, 0, 70, 22), ang=30),
                       rise("Force Jump", h=700, inv=8), counter("Soresu Counter")],
  spd=0.95, pw=1.0, chain=3)
K("leia", "gun", [shot("Pistol Shot", dmg=6, speed=1000, w=18, h=5, su=7, el=13, force=8), lob("Detonator", dmg=11, vx=360, force=20, col="yellow"),
                   lunge_up("Grapple Swing", h=520, fwd=300, dmg=0, pose="PO_SHOOTD"), heal("Rally the Rebels", amount=8, force=40)],
  spd=0.9, pw=0.85, rng=0.9)
K("rey", "staff", [pull("Force Pull", force=20), dash("Staff Dash", dmg=8, lunge=520, pose="PO_STAB", box=(58, 0, 84, 22), ang=30),
                    rise("Skywalker Leap", h=690, inv=8), meditate()],
  spd=0.9, pw=0.95, rng=1.0, chain=3)
K("kylo", "saber", [stunner("Force Freeze", ticks=50, force=30), slam("Crossguard Cleave", dmg=17, su=18, force=12, armor=1),
                     rise("Rage Leap", h=640, inv=6, dmg=8), buff("Unstable Rage", "power", frames=360, force=25)],
  spd=1.1, pw=1.2, rng=1.05, chain=2, armor=("fsmash",), sig={"jab": dict(damage=3.5), "dsmash": dict(rehit=6, active=12, damage=7)})
K("mace", "saber", [push("Force Push", dmg=10, force=24, base=55, scale=1.1), melee("Vaapad Flurry", 2.2, 7, 14, 18, (50, 0, 70, 40), ang=35, base=10, scale=.2, rehit=3, pose="PO_SIDE", force=18, blade=1),
                     rise("Master's Leap", h=700, inv=8), buff("Vaapad Surge", "power", frames=420, force=35)],
  spd=0.95, pw=1.05, chain=3)
K("anakin", "saber", [S("Force Throw", **proj_patch(9, 780, 30, 30, COL["blue"], life=45, base=40, scale=.8, angle=30, startup=14, active=1, endlag=22, force=22, pose="PO_CAST")),
                       dash("Aggressive Lunge", dmg=11, lunge=640, force=15), rise("Force Jump", h=730, inv=8, dmg=7),
                       buff("Rage", "speed", frames=360, force=30)],
  spd=0.88, pw=1.1, chain=3, sig={"fair": dict(damage=11), "uair": dict(damage=8)})
K("ahsoka", "dual", [dash("Force Dash", dmg=7, lunge=560, force=15, box=(40, 0, 70, 44)), melee("Reverse Slash", 5, 5, 6, 12, (46, 0, 66, 40), ang=40, base=25, scale=.5, blade=1, rehit=3, pose="PO_SIDE"),
                      rise("Force Spring", h=720, inv=8, dmg=5), boomer("Twin Saber Throw", col=(240, 250, 255), dmg=7, force=20)],
  spd=0.7, pw=0.8, rng=0.95, chain=3)
K("dooku", "saber", [lightning("Force Lightning", force=30), dash("Makashi Lunge", dmg=10, lunge=700, pose="PO_STAB", box=(60, 0, 80, 20), ang=30),
                      rise("Telekinetic Leap", h=620, inv=8, dmg=5), counter("Makashi Riposte")],
  spd=0.9, pw=1.0, rng=1.05, chain=3)
K("grievous", "dual", [spin("Four-Saber Frenzy", dmg=2.2, ac=28, force=18, box=(0, 0, 130, 70)), stunner("Cough Stun", ticks=40, force=18, box=(50, 0, 70, 44)),
                        lunge_up("Wheel Mode Roll", h=520, fwd=520, dmg=6, inv=6, box=(30, 0, 80, 60)), melee("Saber Sweep", 9, 9, 6, 20, (0, 16, 160, 30), ang=50, pose="PO_DSMASH", force=0, blade=1)],
  spd=0.8, pw=0.95, rng=1.15, chain=3)
K("mando", "gun", [flame("Wrist Flamethrower", force=22), fan("Whistling Birds", dmg=5, count=3, fanang=16, col="orange", force=30, su=14, el=26),
                    rise("Jetpack Boost", h=660, inv=0, dmg=4, force=0, box=(0, 30, 50, 50)), melee("Beskar Spear", 11, 14, 5, 22, (66, 0, 98, 22), ang=35, pose="PO_STAB", force=15)],
  spd=1.05, pw=1.0, armor=("fsmash",))
K("jango", "gun", [burst("Dual Blasters", dmg=2, n=6, gap=3, force=18, col="cyan"), shot("Rocket Barrage", dmg=9, speed=560, w=30, h=10, col="red", su=14, el=22, force=22, base=50, scale=.8, p_count=2, p_fan=10),
                    lunge_up("Jetpack Dash", h=480, fwd=480, dmg=0, pose="PO_RISE"), mine("Seismic Charge", dmg=14, force=25)],
  spd=0.95, pw=1.0)
K("jabba", "heavy", [grabcmd("Tongue Grab", box=(110, 0, 150, 30), su=14, el=30), dash("Belly Bounce", dmg=14, lunge=380, armor=1, force=14, su=14, ac=14),
                      rise("Barge Boost", h=480, inv=0, dmg=8, box=(0, 20, 100, 60)), slam("Crushing Slam", dmg=16, su=24, force=0, box=(40, 20, 120, 60))],
  spd=1.5, pw=1.3, rng=1.2, chain=0, armor=("fsmash", "usmash", "dsmash"))
K("palpatine", "force", [lightning("Force Lightning", dmg=2.0, force=30, ac=30), melee("Cane Strike", 9, 9, 5, 18, (56, 0, 70, 26), ang=40, pose="PO_STAB"),
                          tele("Dark Teleport", dx=220, dy=-140, inv=16), counter("Absorb Counter")],
  spd=1.15, pw=0.85, chain=2)
K("lando", "gun", [shot("Blaster", dmg=6, force=9), gamble("Lucky Gamble"), lunge_up("Smuggler's Hop", h=540, fwd=220, dmg=0, pose="PO_RISE"), counter("Cape Dodge")],
  spd=1.0, pw=0.85, rng=0.95)
K("quigon", "saber", [stunner("Force Persuade", ticks=45, force=25), dash("Lunge Slash", dmg=9, lunge=560, force=10),
                       rise("Jedi Leap", h=680, inv=8), meditate()],
  spd=1.0, pw=1.0, rng=1.05, chain=3, armor=("usmash",))
K("padme", "gun", [shot("Blaster Shot", dmg=6, speed=1000, w=18, h=5, su=7, el=12, force=8), melee("Grapple Pull", 3, 12, 4, 22, (110, 0, 170, 28), ang=170, base=20, scale=.1, pose="PO_SHOOT", force=10),
                    lunge_up("Grapple Rise", h=560, fwd=240, dmg=0, pose="PO_SHOOTD"), counter("Decoy Dodge")],
  spd=0.85, pw=0.8, rng=0.9, chain=3)
K("jarjar", "brawler", [wild("Clumsy Tongue", su=9, ac=6, el=14, box=(60, 0, 90, 56)), dash("Lucky Stumble", dmg=9, lunge=440, random_dmg=1, force=0),
                         rise("Gungan Boing", h=820, inv=0, dmg=4, force=0), gamble("Accidental Genius", force=25)],
  spd=1.0, pw=0.8, rng=1.1, chain=2, sig={"fsmash": dict(random_dmg=1), "dsmash": dict(random_dmg=1)})
K("greedo", "gun", [shot("Quick Blast", dmg=6, speed=1250, su=5, el=13, w=16, force=10, col="green"), dash("Slimy Tackle", dmg=7, lunge=500, force=8),
                     rise("Hover Hop", h=560, inv=0, dmg=0, force=0, box=(0, 20, 50, 40)), counter("Cantina Dodge")],
  spd=0.9, pw=0.75, rng=0.85)
K("bossk", "brawler", [shot("Rifle Shot", dmg=8, speed=1000, col="red", force=14, su=10), melee("Claw Rake", 3, 6, 10, 16, (50, 0, 70, 44), ang=40, base=12, scale=.2, rehit=3, force=0),
                        rise("Reptile Leap", h=640, inv=4, dmg=5, force=0), mine("Trap Mine", dmg=13, force=20, col="yellow")],
  spd=1.0, pw=1.05, rng=1.0)
K("thrawn", "force", [shot("Chiss Pistol", dmg=6, speed=1000, w=18, col="blue", force=8, su=8), drain("Ysalamiri Field", radius=260, force=28),
                       tele("Tactical Retreat", dx=-200, dy=-100, inv=14, force=10), counter("Calculated Counter")],
  spd=1.0, pw=0.85, chain=2)
K("cadbane", "gun", [burst("Dual Blasters", dmg=2.3, n=5, gap=3, force=18, col="orange"), fan("Tri-Shot", dmg=5, count=3, fanang=11, col="yellow", force=24, su=11, el=22, speed=1100),
                      lunge_up("Jet Boots Hop", h=540, fwd=260, dmg=0, pose="PO_RISE"), mine("Detonator", dmg=12, force=22, col="orange")],
  spd=0.9, pw=0.85)
K("wicket", "staff", [S("Slingshot", **proj_patch(5, 640, 14, 14, COL["yellow"], life=70, base=18, scale=.3, angle=40, grav=500, startup=9, active=1, endlag=14, force=8, pose="PO_SHOOT", p_vy=-120)),
                       boomer("Spear Throw", col=(230, 200, 130), dmg=8, force=12), rise("Glider", h=520, inv=0, dmg=0, force=0, box=(0, 10, 60, 50)),
                       mine("Ewok Trap", dmg=11, force=18, col="green")],
  spd=0.75, pw=0.7, rng=0.8, chain=3)
K("r2d2", "droid", [S("Electric Zap", **atk(7, 12, 16, 1.5, 6, .1, 50, (40, 0, 60, 40), "PO_CAST", force=12, rehit=4, fx=3)), dash("Rocket Boosters", dmg=9, lunge=620, force=18, box=(30, 0, 70, 40)),
                     rise("Booster Rise", h=620, inv=0, dmg=4, force=0, box=(0, 28, 50, 40)), stunner("Tool Arm Shock", ticks=36, force=24, box=(40, 0, 60, 40))],
  spd=0.85, pw=0.8, rng=0.8, chain=2)
K("ig88", "gun", [burst("Chain Gun", dmg=2.0, n=8, gap=3, force=22, col="yellow", su=12), stunner("Gas Grenade", ticks=36, force=24, box=(78, 0, 100, 60)),
                   rise("Jet Rise", h=560, inv=0, dmg=4, force=0, box=(0, 30, 50, 50)), buff("Overclock", "speed", frames=420, force=28)],
  spd=1.15, pw=1.1, rng=1.0, chain=2, armor=("fsmash",))
K("ventress", "dual", [boomer("Saber Throw", col=(255, 80, 60), dmg=8, force=18), melee("Aerial Rave", 2.5, 8, 14, 16, (44, 0, 70, 50), ang=50, base=10, scale=.2, rehit=3, blade=1, lunge=300, pose="PO_SIDE", force=16),
                        rise("Nightsister Leap", h=720, inv=8, dmg=5), counter("Nightsister Parry")],
  spd=0.75, pw=0.8, chain=3)
K("revan", "saber", [S("Force Wave", **atk(15, 4, 22, 9, 40, .9, 35, (70, 0, 110, 50), "PO_CAST", force=24, reflect=1)), dash("Stance Slash", dmg=10, lunge=560, force=12),
                      rise("Force Jump", h=700, inv=8), meditate()],
  spd=0.95, pw=1.05, chain=3)
K("grogu", "force", [push("Mini Push", dmg=4, force=15, su=10, el=14, box=(44, 0, 54, 32)), melee("Hop Slap", 4, 5, 4, 12, (30, 0, 40, 30), pose="PO_SIDE", ang=45, base=20, scale=.4),
                      rise("Float Hop", h=520, inv=4, dmg=0, force=0), heal("Healing Hands", amount=12, force=40)],
  spd=0.7, pw=0.65, rng=0.7, chain=2)
K("finn", "saber", [shot("Blaster Shot", dmg=6, force=10, su=8), dash("Saber Rush", dmg=9, lunge=560, force=12), rise("Rebel Jump", h=640, inv=6), counter("Riot Shield")],
  spd=1.0, pw=0.95, chain=3)
K("phasma", "gun", [shot("Chrome Rifle", dmg=9, speed=1000, w=24, force=16, su=11, col="white"), melee("Baton Strike", 8, 9, 4, 18, (56, 0, 80, 26), ang=40, pose="PO_STAB", stun=0, force=0),
                     rise("Command Leap", h=600, inv=4, dmg=4, force=0), buff("Command Order", "armor", frames=300, force=30)],
  spd=1.1, pw=1.0, armor=("fsmash",), chain=2)
K("ackbar", "gun", [shot("Fleet Shot", dmg=7, force=10), mine("It's a Trap!", dmg=14, force=22, col="red"), rise("Admiral's Hop", h=560, inv=0, dmg=0, force=0, box=(0, 20, 50, 40)),
                     heal("Fleet Command", amount=8, force=35)],
  spd=1.1, pw=0.85, rng=0.9, chain=2)
K("fennec", "gun", [shot("Sniper Shot", dmg=12, speed=1500, w=34, h=5, col="red", su=16, el=22, force=24, life=60, base=55, scale=.8),
                     dash("Dash Shot", dmg=7, lunge=520, force=10), lunge_up("Desert Hop", h=540, fwd=240, dmg=0, pose="PO_RISE"), counter("Overwatch")],
  spd=0.85, pw=0.9, rng=0.9)
K("ezra", "staff", [S("Slingshot Blast", **proj_patch(7, 900, 22, 14, COL["blue"], life=55, base=30, scale=.5, angle=20, startup=9, active=1, endlag=16, force=12, pose="PO_SHOOT")),
                     dash("Saber Lunge", dmg=8, lunge=560, pose="PO_STAB", box=(54, 0, 76, 22), force=10), rise("Force Jump", h=700, inv=8), meditate()],
  spd=0.85, pw=0.85, chain=3)

# ---- wave 5: droids and Republic commandos
K("b1", "gun", [burst("E-5 Burst", dmg=1.8, n=5, gap=4, force=14, col="red", su=7), dash("Roger Rush", dmg=7, lunge=520, force=10, su=6, ac=9),
                 lunge_up("Spring Leap", h=560, fwd=240, dmg=0, pose="PO_SHOOTD"), counter("Fold Dodge")],
  spd=0.92, pw=0.75, rng=0.9, chain=2)
K("b2", "gun", [burst("Wrist Blasters", dmg=2.4, n=6, gap=3, force=20, col="red", su=9), dash("Shoulder Charge", dmg=13, lunge=420, armor=1, force=18, su=11, ac=12),
                   rise("Booster Hop", h=520, inv=0, dmg=5, force=0, box=(0, 30, 60, 60)), slam("Armored Slam", dmg=16, su=22, force=15, armor=1)],
  spd=1.0, pw=1.15, rng=1.05, chain=3, armor=("fsmash", "usmash", "dsmash"))
K("droideka", "gun", [burst("Twin Repeaters", dmg=1.6, n=8, gap=3, force=14, col="red", su=6), dash("Wheel Roll", dmg=10, lunge=700, force=16, su=6, ac=12, box=(28, 0, 84, 60)),
                       lunge_up("Wheel Hop", h=480, fwd=380, dmg=5, inv=4, box=(10, 0, 80, 70)), counter("Deflector Shield")],
  spd=1.0, pw=0.9, rng=1.0, chain=0, armor=("fsmash", "dsmash"))
K("commando", "gun", [burst("DC-17m Burst", dmg=2.2, n=4, gap=4, force=16, col="blue", su=7), shot("Sniper Shot", dmg=12, speed=1500, w=34, h=5, col="blue", su=16, el=22, force=24, life=60, base=55, scale=.8),
                       lunge_up("Grapple Line", h=620, fwd=340, dmg=0, pose="PO_SHOOTD"), lob("Thermal Grenade", dmg=13, vx=470, force=22)],
  spd=0.9, pw=0.95, rng=1.0, chain=3)


# ======================================================================================================================
# FINAL SMASHES: every fighter has a named, individually-built cinematic. FSK_* kinds are implemented in game.c.
# ======================================================================================================================
FSK = ["FSK_NONE", "FSK_BURST", "FSK_BEAM", "FSK_BARRAGE", "FSK_FLYBY", "FSK_RAIN", "FSK_SWARM", "FSK_STORM", "FSK_VORTEX", "FSK_CINE", "FSK_RAGE", "FSK_HEAL"]
SHIPS = ["SH_NONE", "SH_FALCON", "SH_GUNSHIP", "SH_SLAVE1", "SH_N1", "SH_CRUISER", "SH_XWING", "SH_TIE", "SH_RAZOR", "SH_SPEEDER"]

def _fsb(kind, col, **kw):
    d = dict(startup=24, active=10, endlag=38, damage=20, base=50, scale=1.7, angle=42, offx=0, offy=0, w=300, h=220, fs=1, fs_kind=FSK.index(kind),
             p_r=col[0], p_g=col[1], p_b=col[2])
    d.update(kw); return d

def fs_burst(col, r=380, dmg=22, **kw): return _fsb("FSK_BURST", col, w=r * 2, h=r * 1.5, damage=dmg, **kw)
def fs_beam(col, length=960, dmg=24, **kw): return _fsb("FSK_BEAM", col, offx=length / 2 + 24, w=length, h=96, damage=dmg, startup=28, active=16, base=44, scale=1.5, angle=28, rehit=6, **kw)
def fs_barrage(col, boom=0, n=3, fan=9, dmg=6, speed=950, active=64, repeat=4, size=(30, 12), **kw):
    return _fsb("FSK_BARRAGE", col, has_proj=1, p_speed=speed, p_life=80, p_w=size[0], p_h=size[1], p_count=n, p_fan=fan, spread=34, repeat=repeat, active=active,
                damage=dmg, base=24, scale=0.95, angle=36, p_boom=boom, **kw)
def fs_flyby(col, ship, dmg=22, size=(190, 84), **kw):
    return _fsb("FSK_FLYBY", col, has_proj=1, p_speed=1500, p_life=104, p_w=size[0], p_h=size[1], pierce=1, ship=SHIPS.index(ship), startup=40, active=1,
                damage=dmg, base=48, scale=1.75, angle=34, endlag=34, **kw)
def fs_rain(col, boom=1, per=2, dmg=9, ship=0, **kw):
    return _fsb("FSK_RAIN", col, has_proj=1, p_speed=0, p_vy=780, p_grav=500, p_life=90, p_w=26, p_h=26, p_count=per, repeat=5, active=70, damage=dmg, base=34, scale=1.2,
                angle=62, p_boom=boom, ship=ship, startup=34, **kw)
def fs_swarm(col, ship="SH_XWING", dmg=7, **kw):
    return _fsb("FSK_SWARM", col, has_proj=1, p_speed=860, p_life=120, p_w=44, p_h=16, p_count=2, repeat=6, active=72, damage=dmg, base=26, scale=1.0, angle=30,
                ship=SHIPS.index(ship), startup=30, **kw)
def fs_storm(col, dmg=3.0, **kw):
    return _fsb("FSK_STORM", col, w=1500, h=1000, rehit=11, active=96, damage=dmg, base=10, scale=0.55, angle=75, stun=18, fx=2, startup=28, endlag=40, **kw)
def fs_vortex(col, r=250, **kw): return _fsb("FSK_VORTEX", col, w=r * 2, h=r * 1.6, startup=52, active=8, damage=24, base=56, scale=1.9, angle=50, endlag=40, **kw)
def fs_cine(col, **kw): return _fsb("FSK_CINE", col, startup=8, active=26, endlag=46, offx=46, w=96, h=80, lunge=820, damage=5, base=0, scale=0, angle=30, **kw)
def fs_rage(col, frames=780, **kw): return _fsb("FSK_RAGE", col, nohit=1, startup=26, active=1, endlag=18, buff_kind=4, buff_frames=frames, refill=100, inv=40, damage=0, **kw)
def fs_heal(col, **kw): return _fsb("FSK_HEAL", col, w=300, h=220, startup=30, active=8, damage=10, base=34, scale=0.9, heal=38, refill=100, endlag=30, **kw)

G, B, R, Y, W, PU, OR, CY = (90, 255, 110), (90, 150, 255), (255, 70, 60), (255, 220, 80), (240, 240, 255), (190, 100, 255), (255, 150, 50), (110, 240, 255)

FINALS = {
    "luke": [fs_burst(B, 400)], "vader": [fs_storm(R)], "yoda": [fs_vortex(G, 280)],
    "han": [fs_flyby(Y, "SH_FALCON")], "boba": [fs_barrage(OR, boom=1, n=3, fan=10, size=(34, 18), speed=820)], "chewbacca": [fs_barrage((255, 170, 70), n=5, fan=7, dmg=7, size=(40, 16))],
    "clone": [fs_rain(W, ship=2)], "maul": [fs_cine(R)], "obiwan": [fs_burst(B, 340, dmg=26)],
    "leia": [fs_swarm(W, "SH_XWING")], "rey": [fs_burst(Y, 360, dmg=24)], "kylo": [fs_rage(R)],
    "mace": [fs_cine(PU)], "anakin": [fs_rage(B, 720)], "ahsoka": [fs_cine(CY)],
    "dooku": [fs_storm((170, 200, 255), 3.4)], "grievous": [fs_cine((180, 220, 120))], "mando": [fs_vortex((60, 60, 70), 230)],
    "jango": [fs_flyby(OR, "SH_SLAVE1")], "jabba": [fs_vortex((120, 160, 60), 270)], "palpatine": [fs_storm(PU, 3.6)],
    "lando": [fs_barrage(Y, n=4, fan=12, dmg=5)], "quigon": [fs_burst(G, 330, dmg=21, drain=1200)], "padme": [fs_flyby((255, 220, 120), "SH_N1", dmg=20)],
    "jarjar": [fs_burst(OR, 330, dmg=18), fs_flyby(Y, "SH_FALCON"), fs_rain(OR, ship=2), fs_storm(CY, 2.6)],
    "greedo": [fs_barrage((120, 255, 120), n=2, fan=14, dmg=7, speed=1100)], "bossk": [fs_rain((255, 90, 60), boom=1, per=2, dmg=10, ship=0)], "thrawn": [fs_burst(B, 360, dmg=19, drain=1200)],
    "cadbane": [fs_barrage((255, 140, 60), n=3, fan=16, dmg=7, speed=1150)], "wicket": [fs_swarm((200, 150, 80), "SH_SPEEDER", dmg=6)],
    "r2d2": [fs_storm(Y, 2.6)], "ig88": [fs_barrage(R, n=2, fan=5, dmg=5, speed=1300, active=84, repeat=2, size=(26, 8))],
    "ventress": [fs_cine(R)], "revan": [fs_vortex(PU, 250)], "grogu": [fs_heal(G)],
    "finn": [fs_swarm(W, "SH_SPEEDER")], "phasma": [fs_rain((200, 200, 215), boom=1, per=3, dmg=8)], "ackbar": [fs_flyby((190, 190, 205), "SH_CRUISER", dmg=26, size=(260, 110))],
    "fennec": [fs_beam((255, 200, 90), 1100, dmg=26)], "ezra": [fs_swarm(B, "SH_TIE", dmg=6)],
    "b1": [fs_rain((255, 90, 70), boom=1, per=2, dmg=9, ship=2)], "b2": [fs_barrage(OR, boom=1, n=3, fan=9, dmg=7, size=(36, 18), speed=800)],
    "droideka": [fs_barrage((255, 80, 60), n=5, fan=7, dmg=6, speed=1100, active=90, repeat=3, size=(28, 10))],
    "commando": [fs_barrage((120, 180, 255), n=3, fan=10, dmg=7, speed=1000, active=80, repeat=3, size=(32, 10))],
}
FS_NAMES = {}

# ---- item attacks (thrown / fired / swung by whoever holds the item)
ITEM_ATTACKS = [
    ("item_td", dict(has_proj=1, p_speed=0, p_life=150, p_w=20, p_h=20, p_grav=1100, p_boom=1, damage=14, base=52, scale=1.6, angle=45, p_r=210, p_g=210, p_b=220)),
    ("item_blaster", dict(has_proj=1, p_speed=1100, p_life=50, p_w=26, p_h=9, damage=4.5, base=10, scale=0.4, angle=20, p_r=255, p_g=90, p_b=70)),
    ("item_bat", dict(startup=8, active=6, endlag=24, damage=15, base=50, scale=1.55, angle=36, offx=42, offy=-4, w=90, h=64, pose=POSES.index("PO_SMASH"))),
    ("item_mine", dict(has_proj=1, mine=1, p_boom=1, p_speed=0, p_life=1800, p_w=22, p_h=14, p_grav=900, damage=12, base=48, scale=1.5, angle=55, p_r=255, p_g=80, p_b=60)),
]
