"""Emit source/data_gen.c / data_gen.h (fighters, attacks, skins, final smashes) from the GDScript data."""
import os, sys, unicodedata
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gdata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
d = gdata.load()
order, P, A, SK, FS = d["order"], d["presets"], d["attacks"], d["skins"], d["fs"]
def ascii_(s): return unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()
def b(v): return int(round(v * 255))
WEAPON = {"none": 0, "saber": 1, "dsaber": 2, "dual": 3, "blaster": 4, "spear": 5}
BODY = {"humanoid": 0, "droid": 1, "hutt": 2}
FSTYPE = {"burst": 0, "beam": 1, "barrage": 2, "random": 3}
FX = {"": 0, "flame": 1, "lightning": 2, "zap": 3}


import kits
FLOAT_FIELDS = ["damage", "base", "scale", "angle", "offx", "offy", "w", "h", "force", "lunge", "lift", "heal", "refill", "drain", "spread", "p_speed", "p_w", "p_h",
                "rise", "tele_x", "tele_y", "p_grav", "p_angle", "p_vy", "p_fan"]
import json
BAL = {}
_bp = os.path.join(os.path.dirname(os.path.abspath(__file__)), "balance.json")
if os.path.exists(_bp): BAL = json.load(open(_bp))
def tune(cid, d):
    """Per-fighter balance multipliers from balance.json (damage and knockback strength)."""
    dm = BAL.get(cid, {}).get("dmg", 1.0)
    if dm != 1.0 and d.get("damage", 0) > 0:
        d["damage"] = d["damage"] * dm; d["base"] = d.get("base", 0) * (1 + (dm - 1) * 0.6)
    lg = BAL.get(cid, {}).get("lag", 1.0)                          # <1 = faster moves (shorter startup and endlag), >1 = slower
    if lg != 1.0:
        for k in ("startup", "endlag"):
            if d.get(k, 0) > 0: d[k] = max(2 if k == "startup" else 3, int(round(d[k] * lg)))
    return d
INT_FIELDS = ["startup", "active", "endlag", "stun", "rehit", "repeat", "fx", "p_life", "chain", "inv", "buff_kind", "buff_frames", "cut_to"]
BYTE_FIELDS = ["armor", "grab", "choke", "reflect", "nohit", "random_dmg", "fs", "spin", "has_proj", "gamble", "p_r", "p_g", "p_b", "blade", "chain_input",
               "boomerang", "mine", "recovery", "pose", "special_kind", "pierce", "p_count", "p_boom", "fs_kind", "ship", "oil"]

# ---- attack list: the few legacy attacks the engine still names (grab, Final Smash bodies) + every kit attack
def from_old(n):
    a = A[n]; pj = a.get("proj")
    d = dict(startup=a["startup"], active=a["active"], endlag=a["endlag"], damage=a["damage"], base=a["base"], scale=a["scale"], angle=a["angle"],
             offx=a["offset"][0], offy=a["offset"][1], w=a["size"][0], h=a["size"][1], armor=1 if a.get("armor") else 0, force=a.get("force", 0),
             grab=1 if a.get("grab") else 0, choke=1 if a.get("choke") else 0, reflect=1 if a.get("reflect") else 0, nohit=1 if a.get("nohit") else 0,
             fs=1 if a.get("fs") else 0, spin=1 if a.get("spin") else 0, stun=int(a.get("stun", 0)), rehit=int(a.get("rehit", 0)),
             repeat=int(a.get("repeat", 0)), lunge=a.get("lunge", 0), lift=a.get("lift", 0), heal=a.get("heal", 0), refill=a.get("refill", 0),
             drain=a.get("drain", 0), spread=a.get("spread", 0), fx=FX[a.get("fx", "")])
    if pj:
        d.update(has_proj=1, p_speed=pj["speed"], p_life=int(pj["life"]), p_w=pj["size"][0], p_h=pj["size"][1],
                 p_r=b(pj["color"][0]), p_g=b(pj["color"][1]), p_b=b(pj["color"][2]))
    return d

ATT = []          # list of (name, dict)
AIDX = {}
def add_attack(name, d):
    AIDX[name] = len(ATT); ATT.append((name, d)); return AIDX[name]
for n in ("grab", "fs_burst", "fs_beam", "fs_barrage"): add_attack(n, from_old(n))

KIT_IDX = {}      # cid -> [17 indices]
FS_IDX = {}       # cid -> Final Smash attack indices
SPEC_NAMES = {}
import kits_alt
for _cid, _alt in kits_alt.ALT.items():
    if len(kits.KITS[_cid]["spec"]) == 4: kits.KITS[_cid]["spec"] = list(kits.KITS[_cid]["spec"]) + list(_alt)
CUT_FIGHTERS = [cid for cid in order if WEAPON[P[cid]["weapon"]] == 2]
for cid in order:
    k = kits.KITS[cid]
    normals = kits.make_normals(k["style"], k["spd"], k["pw"], k["rng"], k["sig"], k["chain"], k["armor"])
    idxs = []
    own = []
    for slot in kits.SLOTS[:13]:
        d = tune(cid, dict(normals[slot])); chain = d.pop("_chain", None)
        d.setdefault("name", kits.NAMES[slot]); d["pose"] = kits.POSES.index(d["pose"])
        i = add_attack("%s_%s" % (cid, slot), {kk: vv for kk, vv in d.items() if kk != "name"}); own.append(i); idxs.append(i)
        if chain:
            prev = i
            for j, cd in enumerate(chain):
                cd = tune(cid, dict(cd)); cd["pose"] = kits.POSES.index(cd.get("pose", "PO_JAB")); cd.pop("name", None)
                ci = add_attack("%s_%s%d" % (cid, slot, j + 2), cd); own.append(ci)
                ATT[prev][1]["chain"] = ci + 1; ATT[prev][1]["chain_input"] = 1; prev = ci
    names4 = []
    for sidx, d0 in enumerate(k["spec"]):
        d = tune(cid, dict(d0)); nm = d.pop("name"); d["pose"] = kits.POSES.index(d.get("pose", "PO_NONE"))
        for fld in ("lift_target", "p_ground"): d.pop(fld, None)
        i = add_attack("%s_%s" % (cid, kits.SLOTS[13 + sidx]), d); idxs.append(i); own.append(i); names4.append(ascii_(nm))
    KIT_IDX[cid] = idxs; SPEC_NAMES[cid] = names4
    if cid in CUT_FIGHTERS:                         # Maul: a narrower blade after his saber is cut
        cutmap = {}
        for i in own:
            nm, d = ATT[i]
            if d.get("blade"):
                c = dict(d); c["w"] = d.get("w", 0) * 0.55 if d.get("w", 0) > 60 else d.get("w", 0)
                c["offx"] = d.get("offx", 0) * 0.8; c["damage"] = d.get("damage", 0) * 0.95; c["startup"] = max(2, d.get("startup", 3) - 1)
                cutmap[i] = add_attack(nm + "_c", c)
        for i, ci in cutmap.items():
            ATT[i][1]["cut_to"] = ci + 1
            if ATT[i][1].get("chain") and (ATT[i][1]["chain"] - 1) in cutmap: ATT[ci][1]["chain"] = cutmap[ATT[i][1]["chain"] - 1] + 1

for cid in order:
    FS_IDX[cid] = []
    for j, d0 in enumerate(kits.FINALS[cid]):
        d = tune(cid, dict(d0)); FS_IDX[cid].append(add_attack("%s_fs%d" % (cid, j + 1), d))

ITEM_IDX = [add_attack(n, dict(d)) for n, d in kits.ITEM_ATTACKS]
NUM_ATT = len(ATT)

def cval(k, v):
    if k in FLOAT_FIELDS: return "%.3ff" % float(v)
    return str(int(v))
def init(name, d):
    parts = []
    for k in INT_FIELDS + BYTE_FIELDS + FLOAT_FIELDS:
        v = d.get(k, 0)
        if v: parts.append(".%s=%s" % (k, cval(k, v)))
    return "{/*%s*/ %s}" % (name, ", ".join(parts))

def preset(cid):
    p = P[cid]; sk = SK[cid]
    return {"id": cid, "name": ascii_(p["name"]), "weight": p["weight"] * BAL.get(cid, {}).get("weight", 1.0), "run": p["run"] * BAL.get(cid, {}).get("speed", 1.0), "air": p["air"] * BAL.get(cid, {}).get("speed", 1.0), "col": p["color"], "skin": p["skin"],
            "blade": p.get("blade", (0.3, 1.0, 0.3)), "weapon": WEAPON[p["weapon"]], "scale": p.get("scale", 1.0), "gravity": p.get("gravity", 1500.0),
            "max_fall": p.get("max_fall", 700.0), "jump": p.get("jump", -520.0), "regen": p.get("force_regen", 0.15),
            "body": BODY[p.get("body", "humanoid")], "arms4": 1 if p.get("arms4") else 0, "fs_name": ascii_(FS[cid][0]), "fs_type": FSTYPE[FS[cid][1]],
            "skins": [ascii_(s[0]) for s in sk]}

hdr = """/* generated by tools/gen_data.py - do not edit */
#ifndef DATA_GEN_H
#define DATA_GEN_H
#define NUM_FIGHTERS %d
#define NUM_ATTACKS %d
enum { W_NONE, W_SABER, W_DSABER, W_DUAL, W_BLASTER, W_SPEAR };
enum { B_HUMANOID, B_DROID, B_HUTT };
enum { FS_BURST, FS_BEAM, FS_BARRAGE, FS_RANDOM };
enum { FX_NONE, FX_FLAME, FX_LIGHTNING, FX_ZAP };
enum { SK_NORMAL, SK_RECHARGE, SK_COUNTER };
enum { %s };
enum { %s };
enum { %s };
enum { M_JAB, M_FTILT, M_UTILT, M_DTILT, M_FSMASH, M_USMASH, M_DSMASH, M_DASH, M_NAIR, M_FAIR, M_BAIR, M_UAIR, M_DAIR, M_NSPEC, M_SSPEC, M_USPEC, M_DSPEC, M_NSPEC2, M_SSPEC2, M_USPEC2, M_DSPEC2, M_COUNT };
typedef struct {
    int startup, active, endlag;
    float damage, base, scale, angle;
    float offx, offy, w, h;
    unsigned char armor; float force;
    unsigned char grab, choke, reflect, nohit, random_dmg, fs, spin, has_proj;
    int stun, rehit, repeat;
    float lunge, lift, heal, refill, drain, spread;
    unsigned char gamble; int fx;
    float p_speed; int p_life; float p_w, p_h; unsigned char p_r, p_g, p_b;
    unsigned char blade;          /* uses the fighter's blade (set at runtime for non-saber fighters) */
    /* moveset v2 */
    int chain, inv, buff_kind, buff_frames, cut_to;        /* chain / cut_to are attack index + 1 (0 = none) */
    unsigned char chain_input, boomerang, mine, recovery, pose, special_kind, pierce, p_count, p_boom, fs_kind, ship, oil;
    float rise, tele_x, tele_y, p_grav, p_angle, p_vy, p_fan;
} Attack;
typedef struct {
    const char *id, *name;
    float weight, run, air;
    unsigned char col[3], skin[3], blade[3];
    int weapon; float scale, gravity, max_fall, jump, force_regen;
    int body, arms4;
    const char *fs_name; int fs_n, fs_atk[4];
    const char *skin_name[3];
    int kit[M_COUNT];
    const char *spec_name[8];
} Preset;
extern const Attack ATTACKS[NUM_ATTACKS];
extern const char *const ATTACK_NAMES[NUM_ATTACKS];
extern const Preset PRESETS[NUM_FIGHTERS];
extern const int ATK_FS[3];   /* burst, beam, barrage */
extern const int ATK_GRAB;
extern const int ATK_ITEM[4];   /* thermal detonator, blaster, practice saber, mine */
extern const unsigned char SKIN_BLADE[NUM_FIGHTERS][3][3];   /* per-skin blade colour, {0,0,0} = use the preset colour */
extern const unsigned char SKIN_COUNT_GEN[NUM_FIGHTERS];       /* skins per fighter when it has more than three (0 = the engine's built-in rule) */
extern const char *const SKIN_NAMES_GEN[NUM_FIGHTERS][16];
#endif
""" % (len(order), NUM_ATT, ", ".join(kits.FSK), ", ".join(kits.SHIPS), ", ".join(kits.POSES))
open(os.path.join(ROOT, "source", "data_gen.h"), "w").write(hdr)

c = ['/* generated by tools/gen_data.py - do not edit */', '#include "data_gen.h"', "", "const Attack ATTACKS[NUM_ATTACKS] = {"]
c += ["    " + init(n, d) + "," for n, d in ATT] + ["};", "", "const char *const ATTACK_NAMES[NUM_ATTACKS] = {"]
c += ['    "%s",' % n for n, d in ATT] + ["};", "", "const int ATK_FS[3] = { %d, %d, %d };" % (AIDX["fs_burst"], AIDX["fs_beam"], AIDX["fs_barrage"]),
                                       "const int ATK_GRAB = %d;" % AIDX["grab"], "const int ATK_ITEM[4] = { %s };" % ", ".join(str(i) for i in ITEM_IDX), "", "const Preset PRESETS[NUM_FIGHTERS] = {"]
for cid in order:
    p = preset(cid); col3 = lambda t: "{%d,%d,%d}" % (b(t[0]), b(t[1]), b(t[2]))
    c.append('    {"%s","%s", %.1ff,%.1ff,%.1ff, %s,%s,%s, %d,%.3ff,%.1ff,%.1ff,%.1ff,%.3ff, %d,%d, "%s",%d,{%s}, {"%s","%s","%s"}, {%s}, {"%s","%s","%s","%s","%s","%s","%s","%s"}},' % (
        p["id"], p["name"], p["weight"], p["run"], p["air"], col3(p["col"]), col3(p["skin"]), col3(p["blade"]), p["weapon"], p["scale"], p["gravity"],
        p["max_fall"], p["jump"], p["regen"], p["body"], p["arms4"], p["fs_name"], len(FS_IDX[cid]), ",".join(str(i) for i in (FS_IDX[cid] + [FS_IDX[cid][0]] * 4)[:4]), *p["skins"], ",".join(str(i) for i in KIT_IDX[cid]), *SPEC_NAMES[cid]))
c.append("};")
import looks
c += ["", "const unsigned char SKIN_BLADE[NUM_FIGHTERS][3][3] = {"]
for cid in order:
    sb = looks.LOOKS[cid].get("skin_blade", {})
    row = []
    for k2 in range(3):
        v = sb.get(k2); row.append("{%d,%d,%d}" % ((b(v[0]), b(v[1]), b(v[2])) if v else (0, 0, 0)))
    c.append("    {%s}," % ",".join(row))
c.append("};")
c += ["", "const unsigned char SKIN_COUNT_GEN[NUM_FIGHTERS] = {"]
for cid in order: c.append("    %d," % (looks.SKIN_COUNTS.get(cid, 0) if cid in looks.SKIN_NAMES else 0))
c += ["};", "", "const char *const SKIN_NAMES_GEN[NUM_FIGHTERS][16] = {"]
for cid in order:
    nm = looks.SKIN_NAMES.get(cid, [])
    c.append("    {%s}," % ", ".join('"%s"' % ascii_(n) for n in nm) if nm else "    {0},")
c.append("};")
open(os.path.join(ROOT, "source", "data_gen.c"), "w").write("\n".join(c) + "\n")
print("wrote data_gen.c/h:", len(order), "fighters,", NUM_ATT, "attacks")
