"""Reads the character / attack / skin / Final Smash data out of the original GDScript files so that the art
generator and the C data generator share one source of truth."""
import os, re

HERE = os.path.dirname(os.path.abspath(__file__))
GD = os.path.join(HERE, "gd_src")

def Color(r, g, b, a=1.0): return (r, g, b, a)
def Vector2(x, y): return (x, y)

def _strip_comments(src):
    out = []
    for line in src.split("\n"):
        res, instr = "", False
        for ch in line:
            if ch == '"': instr = not instr
            if ch == "#" and not instr: break
            res += ch
        out.append(res)
    return "\n".join(out)

def _extract(text, start):
    """text[start] is an opening bracket; return the full bracketed literal."""
    depth, instr = 0, False
    for i in range(start, len(text)):
        c = text[i]
        if c == '"': instr = not instr
        if instr: continue
        if c in "{[(": depth += 1
        elif c in "}])":
            depth -= 1
            if depth == 0: return text[start:i + 1]
    raise ValueError("unbalanced")

def _py(lit):
    lit = re.sub(r'\btrue\b', 'True', lit)
    lit = re.sub(r'\bfalse\b', 'False', lit)
    lit = lit.replace("Vector2.ZERO", "(0.0, 0.0)").replace("Vector2.ONE", "(1.0, 1.0)")
    return lit

def _eval(lit, extra=None):
    ns = {"Color": Color, "Vector2": Vector2, "z": (0.0, 0.0), "one": (1.0, 1.0)}
    if extra: ns.update(extra)
    return eval(_py(lit), {"__builtins__": {}}, ns)

def _const(text, name):
    m = re.search(r'^const %s\s*:?=\s*' % re.escape(name), text, re.M)
    return _extract(text, m.end())

def load():
    fgd = _strip_comments(open(os.path.join(GD, "fighter.gd"), encoding="utf-8").read())
    rgd = _strip_comments(open(os.path.join(GD, "roster.gd"), encoding="utf-8").read())

    # helpers mirroring roster.gd's _p / _a / _proj
    def _p(name, weight, run, air, color, skin, weapon, special, down, extra=None):
        d = {"name": name, "weight": weight, "run": run, "air": air, "color": color, "skin": skin,
             "weapon": weapon, "special": special, "down_special": down}
        d.update(extra or {}); return d
    def _a(startup, active, endlag, damage, base, scl, angle, offset, size, force=0.0, extra=None):
        d = {"startup": startup, "active": active, "endlag": endlag, "damage": damage, "base": base,
             "scale": scl, "angle": angle, "offset": offset, "size": size, "armor": False, "force": force}
        d.update(extra or {}); return d
    def _proj(speed, life, size, color): return {"speed": speed, "life": life, "size": size, "color": color}
    helpers = {"_p": _p, "_a": _a, "_proj": _proj}

    base_presets = _eval(_const(fgd, "BASE_PRESETS"))
    base_attacks = _eval(_const(fgd, "BASE_ATTACKS"))
    m = re.search(r'static func _build_presets\(\) -> Dictionary:\s*return ', rgd)
    roster_presets = _eval(_extract(rgd, m.end()), helpers)
    m = re.search(r'static func _build_attacks\(\) -> Dictionary:.*?return ', rgd, re.S)
    roster_attacks = _eval(_extract(rgd, m.end()), helpers)
    skins = _eval(_const(rgd, "SKINS"))
    fs = _eval(_const(rgd, "FS"))
    order = _eval(_const(rgd, "ORDER"))

    presets = dict(base_presets); presets.update(roster_presets)
    attacks = dict(base_attacks); attacks.update(roster_attacks)
    return {"presets": presets, "attacks": attacks, "skins": skins, "fs": fs, "order": order}

if __name__ == "__main__":
    d = load()
    print(len(d["order"]), "fighters,", len(d["attacks"]), "attacks,", len(d["skins"]), "skin sets,", len(d["fs"]), "final smashes")
    missing = [i for i in d["order"] if i not in d["presets"]]
    print("missing presets:", missing)
    print("example:", d["order"][0], {k: d["presets"][d["order"][0]][k] for k in ("name", "weapon", "special")})
