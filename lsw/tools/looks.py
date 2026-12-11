"""Per-character look definitions. Colours that already exist in the game data (skin tone, blade colour, weapon,
scale) come from the GDScript presets; this file adds outfit/hair/gear details for the art."""
from art import hexc, f2c, shade, mix

def L(**k): return k

H = hexc
LOOKS = {
    "luke":   L(style="tunic", outfit="#E8E2D0", outfit2="#9A8A66", boots="#8A7552", belt="#5A4630", hair="#D9B25C", hairstyle="shaggy",
                skin_blade={0: (0.16, 0.45, 1.0), 1: (0.16, 0.45, 1.0)}, eye="#4A78C0"),
    "vader":  L(style="armor", outfit="#1A1A20", outfit2="#121216", boots="#0C0C10", helmet="#14141A", helmstyle="vader",
                cloak="#0E0E12", chest=True, belt="#1E1E24", glove="#0C0C10", skin="#16161B", prop=dict(tw=8.0, lw=3.6, legw=3.9)),
    "yoda":   L(style="robe", outfit="#C9B38A", outfit2="#5A3E28", boots="#5A3E22", skirt="robe", skirtcol="#C9B38A", belt="#4A3222",
                ears="yoda", prop=dict(leg=8, torso=7, headr=6.3, neck=0.4, arm=7, tw=5.5, lw=2.6, legw=3.0), eye="#7A5A26", wrinkles=True, hair="#E8E8E0", hairstyle="wisps"),
    "han":    L(style="tunic", outfit="#F0F0EC", vest="#25252B", outfit2="#2B3550", boots="#2A1E14", belt="#4A3A28", hair="#5A3A20", hairstyle="shaggy", sleeves=True, eye="#6E5A34"),
    "boba":   L(style="armor", outfit="#6B8560", outfit2="#D6D6CC", boots="#6E6E70", helmet="#6A8A5A", helmstyle="boba", visor="#101016",
                pack=True, belt="#5A4A30", cloak="#6A5A40", cloak_len=0.6, skin="#6A7A5A"),
    "chewbacca": L(style="fur", outfit="#7A4A2A", outfit2="#6A3E22", boots="#4A2E16", skin="#6E4426", hair="#5A3A1E", hairstyle="long", beard=True, bandolier="#4A3020",
                prop=dict(leg=12, torso=11, headr=4.8, arm=10, tw=8.0, lw=3.8, legw=4.2), eye="#3A5A8A"),
    "clone":  L(style="armor", outfit="#EDEDF2", outfit2="#E2E2EA", boots="#C8C8D0", helmet="#F0F0F4", helmstyle="trooper", visor="#101018", belt="#2A2A30", skin="#D8B898",
                prop=dict(headr=4.0, torso=10.2, tw=7.0, lw=3.3, legw=3.6, arm=9.4, leg=13.6, neck=1.1)),
    "maul":   L(style="tunic", outfit="#101010", outfit2="#0C0C0C", boots="#080808", tattoo=True, horns=True, horncol="#CFC4A0", cloak="#0A0A0A", cloak_len=0.6, sleeves=True, eye="#E6B020"),
    "obiwan": L(style="robe", outfit="#C8B08A", outfit2="#6E4030", boots="#7A4A34", skirt="robe", skirtcol="#B89A72", cloak="#6A4E30", cloak_len=0.8,
                belt="#4A3626", hair="#8A5230", hairstyle="short", beard=True, eye="#5A86B0", stache=True),
    "leia":   L(style="dress", outfit="#E6E8EC", outfit2="#E6E8EC", boots="#D8DAE0", skirt="dress", skirtcol="#E6E8EC", belt="#B8BCC4", hair="#5A3A24", hairstyle="leia",
                prop=dict(tw=5.6, lw=2.7, legw=3.0), eye="#5A3A24"),
    "rey":    L(vest="#8A8A86", style="tunic", outfit="#C9BFA5", outfit2="#A89878", boots="#6A5238", belt="#7A5A38", hair="#6B4A30", hairstyle="rey", skirt="tunic", skirtcol="#C9BFA5", sleeves=True,
                prop=dict(tw=5.8, lw=2.8), eye="#7A6A3A"),
    "kylo":   L(style="robe", outfit="#1A1A1F", outfit2="#121216", boots="#0A0A0E", helmet="#3A3A42", helmstyle="kylo", visor="#101014", cloak="#101014",
                skirt="robe", skirtcol="#1A1A1F", crossguard=True, glove="#101014", skin="#E6C8A8"),
    "mace":   L(style="robe", outfit="#B49A6C", outfit2="#E2D8BC", boots="#4A3424", skirt="robe", skirtcol="#B89A6A", cloak="#4A3424", cloak_len=0.8, belt="#5A4630", eye="#3A2616"),
    "anakin": L(style="robe", outfit="#4A3426", outfit2="#6A4A32", boots="#3A281C", skirt="robe", skirtcol="#4A3426", cloak="#5A4030", cloak_len=0.8,
                belt="#3E2C20", hair="#7A5230", hairstyle="shaggy", glove="#1E1812", eye="#4A78B0", scar=True),
    "ahsoka": L(skin="#D9742E", glove="#8A2A28", style="tunic", outfit="#8A2A28", outfit2="#C8C8CC", boots="#7A2A24", belt="#8A2A28", skirt="tunic", skirtcol="#D4A4A8", lekku=True, montrals=True,
                sleeves=True, blade=(0.3, 1.0, 0.3), prop=dict(tw=5.8, lw=2.7, legw=3.0), skin_blade={1: (1.0, 1.0, 1.0)}, eye="#3A78D0", markings=True),
    "dooku":  L(style="robe", outfit="#1E1620", outfit2="#120E16", boots="#0A080C", skirt="robe", skirtcol="#1E1620", cloak="#3A2A20", cloak_len=0.9,
                hair="#E0E0E0", hairstyle="sleek", eye="#6A8AA0", goatee=True, stache=True),
    "grievous": L(style="armor", outfit="#DAD3BC", outfit2="#3A3E46", boots="#2C3036", helmet="#E0D9C2", helmstyle="grievous",
                arms4=True, skin="#8A8C92", glove="#2A2D33", eye="#E0402A", belt="#2A2D33", prop=dict(leg=15, torso=9, headr=4.2, arm=11, tw=5.0, lw=2.0, legw=2.4)),
    "mando": L(style="armor", outfit="#767C86", outfit2="#4A4034", boots="#8A6A44", helmet="#7C828C", helmstyle="mando", visor="#080810", cloak="#5A5A60", cloak_len=0.85, pack=True, belt="#4A3626", glove="#1E1E22", skin="#767C86"),
    "jango": L(style="armor", outfit="#A8ADB8", outfit2="#5A6A98", boots="#16161C", helmet="#B4BAC4", helmstyle="mando", visor="#080810", pack=True, belt="#6A4A2E", glove="#1E2848", skin="#A8ADB8"),
    "jabba":  L(body="hutt", outfit="#5F6B38", skin="#B88A58"),
    "palpatine": L(style="robe", outfit="#2C2C31", outfit2="#1C1C20", boots="#08080A", skirt="robe", skirtcol="#101014", hood="#101014", cloak="#0A0A0E",
                wrinkles=True, skin="#C8B6A2", eye="#D8AA18"),
    "lando": L(style="tunic", outfit="#4A78C0", outfit2="#1E2C4A", boots="#16161A", cape_back="#3F6FB8", belt="#16161A", glove="#16161A", hair="#1A1410", hairstyle="short", stache=True, sleeves=True, eye="#3A2A1C"),
    "quigon": L(style="robe", outfit="#C0AC80", outfit2="#4A3626", boots="#3A2A1E", skirt="robe", skirtcol="#C0AC80", cloak="#5A4430", cloak_len=0.8,
                hair="#7A6448", hairstyle="long", beard=True, eye="#5A7A9A", stache=True),
    "padme":  L(style="tunic", outfit="#EAE4D4", outfit2="#E0D8C4", boots="#E6DEC8", belt="#E2DAC6", hair="#4A2E22", hairstyle="padme", cloak="#E4DAC4", cloak_len=0.55, sleeves=True, prop=dict(tw=5.4, lw=2.6, legw=3.0), eye="#4A3020"),
    "jarjar": L(style="tunic", outfit="#7A5C3A", outfit2="#5E4630", boots="#3A2E1E", skin="#C98A58", ears="long", eye="#E8A020", scale=1.05,
                prop=dict(leg=14.5, torso=8.8, neck=4.0, headr=3.8, arm=11, tw=5.4, lw=2.5, legw=2.9), snout=True),
    "greedo": L(style="tunic", outfit="#3E7468", outfit2="#3E7468", boots="#D8D4C8", skin="#6FA454", snout=True, belt="#9A9A9E", vest="#A58A5E", eye="#1A1A5A", sleeves=True),
    "bossk": L(style="tunic", outfit="#B8A040", outfit2="#A89038", boots="#6A4E32", skin="#7A5A3A", jawtusks=True, eye="#E08A20", vest="#E6E4DA", bandolier="#8A8A8E", belt="#B49A68", sleeves=True),
    "thrawn": L(style="tunic", outfit="#F4F4F6", outfit2="#EEEEF0", boots="#101014", skin="#4A78C8", hair="#101018", hairstyle="sleek", eye="#D8281E", belt="#1E1E22", glove="#101014", sleeves=True),
    "cadbane": L(style="coat", outfit="#4A3322", outfit2="#4F5E78", boots="#16161A", skirt="coat", skirtcol="#4A3322", hat="#3A2A1C", belt="#9A6A3A", skin="#3F74B8", eye="#E02A1E", vest="#8A7550", glove="#3A2A1C", bandolier="#9A6A3A", sleeves=True, tubes=True),
    "wicket": L(style="fur", outfit="#7A5230", outfit2="#6A4424", boots="#5A3A20", skin="#D8C09A", hood="#8E6E48", scale=0.6,
                prop=dict(leg=8, torso=8, headr=6.6, neck=0.3, arm=7, tw=8.5, lw=3.4, legw=3.6)),
    "r2d2":   L(body="droid", outfit="#E6ECF4", accent="#2C4A9A"),
    "ig88": L(style="armor", outfit="#2A2C32", outfit2="#9AA0A8", boots="#2E3034", helmet="#2E3036", helmstyle="slit", visor="#D82A1E", bandolier="#9AA0A8", skin="#2A2C32",
                prop=dict(leg=15, torso=10, headr=4.0, tw=5.6, lw=2.6, legw=3.0)),
    "ventress": L(style="tunic", outfit="#1F2B55", outfit2="#C4C7D0", boots="#8E919A", skirt="tunic", skirtcol="#C9A468", belt="#B8BBC4", skin="#D4D8DC", eye="#7ACFE0", glove="#C4C7D0", sleeves=True,
                prop=dict(tw=5.6, lw=2.6, legw=3.0), tattoo2=True),
    "revan": L(style="robe", outfit="#16161A", outfit2="#101014", boots="#18181C", skirt="robe", skirtcol="#16161A", cloak="#101014", cloak_len=0.85, helmet="#5E5E66", helmstyle="slit", visor="#D8201A", belt="#6A1A1A", vest="#9A7436", glove="#101014"),
    "grogu": L(style="robe", outfit="#C8B898", outfit2="#A89878", boots="#8A7A5A", skin="#A8C07A", skirt="robe", skirtcol="#C8B898", ears="big",
                prop=dict(leg=6, torso=7, headr=7.4, neck=0.3, arm=6, tw=5.6, lw=2.4, legw=2.6), eye="#241510", hair="#C8B898", hairstyle="wisps"),
    "finn":   L(style="tunic", outfit="#7A3A2E", outfit2="#26262A", boots="#2A2A30", hair="#101010", hairstyle="curly", sleeves=True, eye="#3A2616"),
    "phasma": L(style="armor", outfit="#C9CDD4", outfit2="#1A1A1E", boots="#1A1A1E", helmet="#D8DCE4", helmstyle="trooper", visor="#3A3430", cloak="#16161C", cloak_len=0.85, glove="#101014",
                skin="#C9CDD4", prop=dict(leg=14.5, torso=10)),
    "ackbar": L(style="tunic", outfit="#F2F0EA", outfit2="#CFC4A0", boots="#E8E8E4", skin="#E08A68", fins=True, eye="#101010", belt="#E4E2DA", sleeves=True, prop=dict(headr=5.2)),
    "fennec": L(style="armor", outfit="#1B1B20", outfit2="#222228", boots="#17171B", skin="#E0C0A0", hair="#3A2A1E", hairstyle="ponytail", belt="#2A2A30", glove="#17171B", skirt="tunic", skirtcol="#D26A22", sleeves=True, eye="#4A3020"),
    "ezra": L(style="tunic", outfit="#34508C", outfit2="#3C3C46", boots="#1E2030", skin="#E0C0A0", hair="#1B1B2E", hairstyle="shaggy", belt="#C4742A", glove="#C4742A", sleeves=True, eye="#3A78C0"),
}

COLOR_KEYS = ("outfit", "outfit2", "boots", "belt", "hair", "helmet", "visor", "cloak", "skirtcol", "hood", "hat", "vest", "bandolier",
              "glove", "skin", "horncol", "cape_back", "eye", "accent", "paint2", "paint3")

def build_spec(cid, data, skin_index=0, cut=False):
    """Merge game data + look table into a drawing spec for one fighter and skin."""
    pre = data["presets"][cid]
    look = dict(LOOKS[cid])
    spec = dict(scale=pre.get("scale", 1.0), weapon=pre.get("weapon", "none"), blade=f2c(pre.get("blade", (0.3, 1.0, 0.3))),
                skin=f2c(pre["skin"]))
    if "scale" in look: spec["scale"] = look.pop("scale")
    if "blade" in look: spec["blade"] = f2c(look.pop("blade"))
    skin_blade = look.pop("skin_blade", {})
    for k, v in look.items():
        spec[k] = H(v) if k in COLOR_KEYS and isinstance(v, str) else v
    spec.setdefault("outfit2", shade(spec.get("outfit", (90, 90, 90)), 0.7))
    spec.setdefault("boots", (40, 30, 24))
    spec.setdefault("style", "tunic")
    # skins: [name, robe colour (0..1), blade colour (0..1)]
    entry = data["skins"].get(cid, [["Default"]])
    if skin_index > 0 and skin_index < len(entry):
        sk = entry[skin_index]
        if len(sk) > 1 and sk[1] is not None:
            new = f2c(sk[1])
            old = spec.get("outfit", new)
            spec["outfit"] = new
            spec["outfit2"] = mix(spec["outfit2"], shade(new, 0.75), 0.6)
            if "skirtcol" in spec: spec["skirtcol"] = new
            if "cloak" in spec: spec["cloak"] = shade(new, 0.75)
            if "cape_back" in spec: spec["cape_back"] = shade(new, 0.9)
            if "helmet" in spec: spec["helmet"] = new
            if "hood" in spec: spec["hood"] = shade(new, 0.9)
            if spec.get("body") == "hutt": spec["skin"] = new
            if spec.get("body") == "droid": spec["accent"] = new
        if len(sk) > 2 and sk[2] is not None:
            spec["blade"] = f2c(sk[2])
    if skin_index in skin_blade:
        spec["blade"] = f2c(skin_blade[skin_index])
    for k, v in SKIN_OVER.get(cid, {}).get(skin_index, {}).items():     # per-skin accuracy overrides (skin tone, gear, flags...)
        if v is None: spec.pop(k, None)
        elif k == "blade": spec[k] = H(v) if isinstance(v, str) else f2c(v)
        elif k in COLOR_KEYS and isinstance(v, str): spec[k] = H(v)
        else: spec[k] = v
    if cut:                                     # Maul after his saber is cut: single blade, shorter
        spec["weapon"] = "saber"; spec["blade_len"] = 12.0
    return spec

# Per-skin overrides, applied AFTER the colour remap. Keys are look keys (colours as "#RRGGBB", flags, styles); None removes a key.
# Researched against costume references (501st / Rebel Legion libraries, film and show stills described in text).
SKIN_OVER = {
 "luke": {
  1: dict(outfit="#E2701C", outfit2="#C85E16", vest="#EEEEEA", glove="#16161A", boots="#1A1A1E", belt="#8A8E96", sleeves=True,
          helmet="#EDEDE8", helmstyle="dome", visor="#26262E"),
  2: dict(outfit="#16161A", outfit2="#101014", boots="#0E0E12", belt="#2A2A30", glove="#101014", cloak="#101014", cloak_len=0.8, vest=None)},
 "vader": {
  3: dict(helmet=None, helmstyle=None, visor=None, skin="#D9B0A2", scar=True, wrinkles=True, damaged=True, cloak="#1C1416", outfit="#1E1C22", outfit2="#161418",
          glove="#0E0E12", belt="#2A1E1E"),
  1: dict(outfit="#1A1A20", outfit2="#121216", boots="#0C0C10", helmet="#202028", cloak="#2A0E10", belt="#2A1618"),
  2: dict(outfit="#46464E", outfit2="#32323A", boots="#2A2A32", helmet="#3C3C46", cloak="#2E2E36", belt="#3A3A44", glove="#2A2A30")},
 "yoda": {
  1: dict(outfit="#7A6A48", skirtcol="#7A6A48", outfit2="#D8C9A0"),
  2: dict(outfit="#6B7A48", skirtcol="#6B7A48", outfit2="#4C3C26", belt="#3A2A1C")},
 "han": {
  1: dict(outfit="#6E4E34", vest="#6E4E34", outfit2="#7C7456", boots="#3A2A1C", belt="#4A3A28"),
  2: dict(outfit="#6E7A4C", vest="#5E6A3E", outfit2="#6A6044", boots="#3A2E1E", belt="#4A4028")},
 "boba": {
  1: dict(outfit="#55775A", helmet="#4C6E50", cloak="#1C1C20", cloak_len=0.9, outfit2="#1F1F24", belt="#7A5A2E", boots="#6A3028", glove="#1A1A1E", paint2="#D8902A", paint3="#7A362E"),   # Mandalorian Return (Book of Boba Fett): dark green armour, orange pauldron and knees, maroon gauntlets, black suit and long cloth
  2: dict(outfit="#E6E6E8", helmet="#E8E8EA", outfit2="#3A5CAA", cloak="#3A5CAA", belt="#B83228", boots="#B83228")},
 "chewbacca": {
  1: dict(outfit="#7A4A2A", bandolier=None, boots="#4A2E16"),
  2: dict(outfit="#5A4026", outfit2="#4A3220", bandolier="#6A5A3A", belt="#7A6A48", boots="#3A2812")},
 "clone": {
  0: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A"),
  1: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#2A5CB8", paint2="#1F4A9C"),
  2: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#3A2E1A", glove="#24242A", vest="#E5731A", paint2="#E5731A", paint3="#F2C21A",
          skirt="tunic", skirtcol="#E5731A"),
  3: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#C42A24", belt="#B02420", glove="#24242A", vest="#C42A24", paint2="#C42A24", paint3="#C42A24"),       # Coruscant Guard shock trooper: red pauldrons, knees, belt and boots
  4: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#5CB53C", paint2="#5CB53C", paint3="#4A9A30"),       # Gree, 41st Elite Corps: green
  5: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#E8902A", paint2="#E8902A", paint3="#E8902A"),       # Boil, Ghost Company 212th: orange patches
  6: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#6E3E22", belt="#3A2A1C", glove="#24242A", vest="#7A4A2A", paint2="#6E3E22", paint3="#7A4A2A"),       # Sinker: brown pauldron and boots
  7: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#C9B22A", paint2="#C9B22A", paint3="#C9B22A", accent="#C9B22A"),   # Sergeant: yellow arms
  8: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#2F6FD0", paint2="#2F6FD0", paint3="#2F6FD0", accent="#2F6FD0"),   # Lieutenant: blue arms
  9: dict(outfit="#E8832A", outfit2="#24242A", helmet="#E8832A", boots="#E8832A", belt="#2A2A30", glove="#24242A", vest="#EDEDF2", paint2="#EDEDF2", paint3="#EDEDF2", accent="#E8832A"),
  10: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#7C838E", paint2="#7C838E", paint3="#5A616C"),                                       # Wolfpack, 104th: grey markings
  11: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#3A2E1A", glove="#24242A", vest="#E2B91E", paint2="#E2B91E", paint3="#C99A10", skirt="tunic", skirtcol="#E2B91E"),   # Bly, 327th Star Corps: yellow with a kama
  12: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#1E3F8F", glove="#24242A", vest="#1E3F8F", paint2="#1E3F8F", paint3="#1E3F8F", skirt="tunic", skirtcol="#1E3F8F"),   # ARC trooper: dark blue with a kama
  13: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", belt="#2A2A30", glove="#24242A", boots="#B59A5E", vest="#B59A5E", paint2="#B59A5E", paint3="#8C7440"),                      # 91st Recon: desert tan
  14: dict(outfit="#EDEDF2", outfit2="#24242A", helmet="#F0F0F4", boots="#E4E4EC", belt="#2A2A30", glove="#24242A", vest="#D13A34", paint2="#D13A34", paint3="#EDEDF2"),                                       # Medic: red markings
  15: dict(outfit="#2A2C34", outfit2="#16161A", helmet="#30323A", boots="#2A2C34", belt="#16161A", glove="#16161A", vest="#4A4D58", paint2="#4A4D58", paint3="#4A4D58")},   # Night Ops: dark armour   # Ordnance specialist: orange armour with white panels
 "maul": {
  1: dict(cyborg=True, outfit="#C02218", outfit2="#4A4C58", boots="#3A3C46", cloak=None, horncol="#D8C070", glove="#26262C", belt="#3A3C46", sleeves=False),
  2: dict(skin="#D8B22A", horns9=True, horncol="#D4B848", outfit="#16161A", outfit2="#5A5C62", boots="#101012", belt="#6E7076",
          glove="#4A4C52", cloak="#2E2E34", cloak_len=0.5, sleeves=False, eye="#E6B020")},
 "obiwan": {
  0: dict(beard=False, stache=False, hair="#7A4A28", cloak="#5E4228", cloak_len=0.7),
  1: dict(style="armor", outfit="#EEEEF0", outfit2="#6A5A48", boots="#E8E8EC", chest=True, belt="#C8742A", glove="#6A4E34", cloak="#6A4E30", skirt=None),
  2: dict(outfit="#A8987C", skirtcol="#A8987C", cloak="#7A6A52", cloak_len=0.9, boots="#5A4A34", hair="#CFCFCF")},
 "leia": {
  0: dict(style="tunic", skirt=None, outfit="#CFCFD4", outfit2="#9A9AA0", boots="#8A7A68", belt="#6A5A48", sleeves=True),
  1: dict(style="tunic", skirt=None, outfit="#C8B898", outfit2="#6A4A30", vest="#4A3828", glove="#C8B898", boots="#C0AE90", cloak="#B8AA90", cloak_len=0.5,
          bandolier="#9A9AA0", helmet="#5A4030", helmstyle="dome", visor="#1A1A1E", sleeves=True),
  2: dict(style="tunic", skirt=None, outfit="#6A7A4A", outfit2="#6A5A3A", boots="#4A3A28", cloak="#7A8A52", cloak_len=0.55, sleeves=True)},
 "rey": {
  1: dict(outfit="#5A6680", outfit2="#3A4458", vest="#8A8A90", boots="#3A3228", belt="#5A4A38"),
  2: dict(outfit="#F2EFE6", outfit2="#E2DCC8", skirtcol="#F2EFE6", vest="#E8E2D0", boots="#8A7050", belt="#8A6A44")},
 "kylo": {
  1: dict(helmet=None, hair="#1A1210", hairstyle="long", scar=True, eye="#3A2A1C", outfit="#26262E", cloak="#1A1A22"),
  2: dict(outfit="#1A1A1F", helmet="#6A5A58", visor="#C02A1E", cloak="#2A0E0E", belt="#5A1A1A")},
 "mace": {
  1: dict(outfit="#5A4A38", outfit2="#C8BC9A", skirtcol="#5A4A38", cloak="#3A2C20", belt="#3A2E22", boots="#2E2218"),
  2: dict(outfit="#4A2A68", outfit2="#C9A53A", skirtcol="#4A2A68", cloak="#2E1A44", belt="#C9A53A", boots="#2A1E34")},
 "anakin": {
  1: dict(style="armor", outfit="#E4E4EA", outfit2="#2A3A66", cloak="#5A4030", belt="#3E2C20", chest=True, skirt=None),
  2: dict(outfit="#2A1E18", outfit2="#1E1612", skirtcol="#2A1E18", cloak="#2E2018", cloak_len=0.9, eye="#E6B020", skin="#CC9378", scar=True)},
 "ahsoka": {
  1: dict(outfit="#B8BAC2", outfit2="#2A2A30", skirtcol="#2A2A30", boots="#2A2A30", glove="#2A2A30", belt="#2A2A30", skin="#C86A28"),
  2: dict(outfit="#7A6A52", outfit2="#C8C0A8", skirtcol="#B8AE96", cloak="#6A5A44", cloak_len=0.85, boots="#3A3228", glove="#2A2A2E", belt="#3A3228",
          skin="#C86A28", blade="#F4F8FF")},
 "dooku": {
  1: dict(outfit="#1E1620", outfit2="#120E16", skirtcol="#1E1620", cloak="#5A2234"),
  2: dict(style="armor", outfit="#5E6068", outfit2="#2A2A30", cloak="#2A2028", boots="#16161A", belt="#3A3A44", glove="#16161A", chest=True, skirt=None)},
 "grievous": {
  1: dict(outfit="#4A3A2A", outfit2="#3A2E22", helmet="#4A3C2E", skin="#7A8A58", cloak="#3A2E22", cloak_len=0.85, belt="#2A2018"),
  2: dict(outfit="#F0F0F6", outfit2="#9AA0AA", helmet="#F4F4FA", skin="#B8BCC6", glove="#8A909A")},
 "mando": {
  1: dict(outfit="#7E5438", helmet="#8A5A3C", glove="#3A2E24"),
  2: dict(outfit="#2A2A32", helmet="#303038", cloak="#1C1C22", glove="#18181C", belt="#2A2A30", boots="#1A1A1E")},
 "jango": {
  0: dict(outfit="#8A9CC4", helmet="#A8B4CC", outfit2="#3A5A9A", belt="#6A4A2E"),
  1: dict(outfit="#8E9098", helmet="#8A8E96", glove="#3A3E48", outfit2="#4A5058"),
  2: dict(outfit="#D6AE3A", helmet="#E0B83E", outfit2="#8A6A22", glove="#7A5A1C", belt="#5A3A1A", visor="#1A1208")},
 "jabba": {
  1: dict(skin="#8A6A3C", outfit="#6A4A26"),
  2: dict(skin="#8C8A4A", outfit="#4A5A32")},
 "palpatine": {
  1: dict(outfit="#7A1E22", outfit2="#E8DCC0", skirtcol="#7A1E22", cloak="#5A1418", hood=None, hair="#CFCFCF", hairstyle="sleek"),
  2: dict(outfit="#0C0C10", cloak="#08080A", hood="#0A0A0C", skin="#B0A08E")},
 "lando": {
  1: dict(outfit="#6A5A44", outfit2="#3A2E24", vest="#8A6A3A"),
  2: dict(cape_back=None)},
 "quigon": {
  1: dict(outfit="#D4C8A8", outfit2="#C0B290", skirtcol="#D4C8A8", cloak=None, boots="#6A5A44", hair="#8A7A62"),
  2: dict(outfit="#B8A47C", outfit2="#5A4430", skirtcol="#B8A47C", cloak="#4A3A2A", cloak_len=0.95, belt="#4A3A28")},
 "padme": {
  0: dict(style="dress", skirt="dress", outfit="#8A1E24", outfit2="#C9A53A", skirtcol="#8A1E24", belt="#C9A53A", cloak=None, boots="#4A1A1E",
          hair="#2A1A14", hairstyle="bun", skin="#F2E6E0"),
  1: dict(style="dress", skirt="dress", outfit="#3A4F9A", skirtcol="#3A4F9A", belt="#C0C4D0", boots="#2A3A6A", cloak=None)},
 "jarjar": {
  1: dict(vest="#C9A53A"),
  2: dict(eye="#E02A1E", skin="#6A4A38")},
 "greedo": {
  1: dict(skin="#4E7C3C", vest="#7A6446"),
  2: dict(skin="#C8B84A", outfit="#8A7A2E", vest="#7A5A34")},
 "bossk": {
  1: dict(outfit="#7A5A34", vest="#4A3A28", bandolier="#6A5A3A"),
  2: dict(outfit="#8C8E94", outfit2="#7A7C82", skin="#6A7A50")},
 "thrawn": {
  1: dict(boots="#101014", belt="#C8A83A", glove="#E4E4EA", outfit2="#DADAE2"),
  2: dict(outfit="#2A3A5A", outfit2="#222E48", glove="#101014")},
 "cadbane": {
  1: dict(outfit="#8A2A2A", skirtcol="#8A2A2A", hat="#5A1E1E"),
  2: dict(outfit="#1E1E24", skirtcol="#1E1E24", hat="#16161A", vest="#3A3A44")},
 "wicket": {
  1: dict(markings=True, hood="#8A4A30"),
  2: dict(hood="#7A5A7A")},
 "r2d2": {
  1: dict(outfit="#3C5CC0", accent="#E6ECF4"),
  2: dict(outfit="#E6BF33", accent="#9A7A22")},
 "ig88": {
  1: dict(outfit="#6A4A38", helmet="#6E4E3C", outfit2="#8A6A50", bandolier="#6A5A48"),
  2: dict(outfit="#7A1E1E", helmet="#8A2424", visor="#FFD02A")},
 "ventress": {
  1: dict(outfit="#5A3E2C"),
  2: dict(outfit="#16111C", belt="#6A1A22")},
 "revan": {
  0: dict(outfit="#B49A6C", outfit2="#5A4430", skirtcol="#B49A6C", cloak="#5A4430", belt="#6A4A2A", vest="#8A6A3A", helmet="#6E6E78"),
  1: dict(helmet="#2E2E34", vest="#5A5A62"),
  2: dict(outfit="#5A5A62", helmet="#C8C8D0", cloak="#3A3A42")},
 "grogu": {
  1: dict(outfit="#7A9A78"),
  2: dict(outfit="#B8B8C4", belt="#8A8A96")},
 "finn": {
  0: dict(outfit="#1E1E22", outfit2="#16161A", boots="#16161A", sleeves=True),
  1: dict(outfit="#7E3A2C"),
  2: dict(style="armor", outfit="#EEEEF2", outfit2="#E4E4EA", helmet="#F0F0F4", helmstyle="trooper", visor="#101018", boots="#D8D8E0", chest=True)},
 "phasma": {
  1: dict(outfit="#8C8C99", helmet="#9A9AA6", cloak="#2A2A30"),
  2: dict(outfit="#C9CDD4", belt="#D4B24A", helmet="#D8DCE4", glove="#D4B24A", boots="#D4B24A", cloak="#16161C")},
 "fennec": {
  2: dict(cloak="#B89A6A", cloak_len=0.8)},
 "ezra": {
  2: dict(outfit="#E8E8EE", outfit2="#26262E", cloak="#2A2A32")},
}

# Padawans wear the braid (the skin named "Padawan" is skin 0 for these three)
for _cid in ("obiwan", "anakin", "ezra"):
    SKIN_OVER.setdefault(_cid, {}).setdefault(0, {})["braid"] = True


# ======================================================================================================================
# WAVE 5: B1 battle droid, B2 super battle droid, droideka, Republic commando. Up to 10 skins each (SKIN_COUNTS / SKIN_NAMES).
# The droids use their own body builders (body = "b1" / "b2" / "deka" in source/model_body.h); the commando shares the armoured humanoid.
# Colour roles for the droids: outfit = main plating, outfit2 = dark joints and frame, boots = feet, skin = inner frame, accent = marking colour
# (chest/shoulder plates, rocket arm, panels), paint2 = head cap / second marking, eye = photoreceptors.
# ======================================================================================================================
SKIN_COUNTS = {"vader": 4, "clone": 16, "b1": 10, "b2": 10, "droideka": 10, "commando": 10}
SKIN_NAMES = {
    "b1": ["Standard Tan", "Security Red", "Pilot Blue", "Commander Yellow", "Geonosis Rust", "Light Grey", "Rocket Droid", "Firefighter", "AAT Driver", "Heavy Grey-Red"],
    "b2": ["Gunmetal", "Geonosis Bronze", "Chrome Silver", "B2-RP Rocket Trooper", "B2-HA Commander", "Heavy Weapons", "Obsidian", "Rust Worn", "Crimson Guard", "Gold Plated"],
    "droideka": ["Standard Bronze", "Rust Red", "Gunmetal", "Chrome", "Geonosis Sand", "Black Ops", "Crimson Elite", "Arctic White", "Gold Plated", "Cobalt Blue"],
    "commando": ["Delta-38 Boss", "Delta-40 Fixer", "Delta-62 Scorch", "Delta-07 Sev", "Gregor Camo", "Black Ops", "Training Armor", "Reserve White", "Arctic Recon", "Desert Recon"],
}
LOOKS.update({
    "b1": L(body="b1", style="tunic", outfit="#CDB886", outfit2="#6E6046", boots="#B8A070", skin="#4A4438", accent="#B8A070", glove="#5A5242", eye="#16161A",
            prop=dict(leg=15.0, torso=8.0, neck=3.0, headr=3.8, arm=10.5, tw=4.0, lw=1.6, legw=1.8)),
    "b2": L(body="b2", style="armor", outfit="#8E8678", outfit2="#3A3834", boots="#6E685E", skin="#2E2C2A", accent="#E03A28", glove="#3A3834", eye="#E83020",
            prop=dict(leg=12.5, torso=10.5, neck=0.4, headr=4.6, arm=10.0, tw=8.4, lw=3.4, legw=3.4)),
    "droideka": L(body="deka", style="armor", outfit="#8A5A40", outfit2="#2A2826", boots="#2A2826", skin="#2A2826", accent="#C8B8A0", glove="#2A2826", eye="#E83020",
            prop=dict(leg=12.0, torso=9.0, neck=0.5, headr=4.4, arm=9.0, tw=7.0, lw=2.8, legw=3.0)),
    "commando": L(style="armor", outfit="#EDEDF2", outfit2="#24242A", boots="#E4E4EC", helmet="#EEEEF2", helmstyle="mando", visor="#5CC8F2", belt="#2A2A30", glove="#1C1C20",
            skin="#D2A27E", vest="#D8541E", paint2="#D8541E", paint3="#EDEDF2", pack=True, eye="#5A3A24",
            prop=dict(leg=14.0, torso=10.4, headr=4.2, tw=7.0, lw=3.3, legw=3.7, arm=9.6, neck=1.0)),
})
SKIN_OVER.update({
 "b1": {
  0: dict(), 1: dict(accent="#A02A26"), 2: dict(accent="#2C5CB0"), 3: dict(accent="#E8B820", paint2="#E8B820"),
  4: dict(outfit="#B0683C", outfit2="#6A3E26", accent="#8A4A2A", boots="#8A5A38"),
  5: dict(outfit="#B8BCC2", outfit2="#6A6E76", accent="#8A8E96", boots="#9A9EA6"),
  6: dict(outfit="#E07A2A", outfit2="#1E1E22", accent="#1E1E22", boots="#2A2A2E"),
  7: dict(outfit="#202024", outfit2="#3A3A40", accent="#E8C020", paint2="#C42A24", boots="#2A2A2E"),
  8: dict(accent="#3C9A4C"),
  9: dict(outfit="#8A8E96", outfit2="#4A4C54", accent="#7A2420", boots="#5A5E66")},
 "b2": {
  0: dict(), 1: dict(outfit="#A67C54", boots="#8A6644"), 2: dict(outfit="#B8BCC2", outfit2="#5A5E66", boots="#8E929A"),
  3: dict(outfit="#C8CCD4", outfit2="#4A4C54", accent="#2F5FA8", paint2="#2F5FA8", boots="#9A9EA6", pack=True),
  4: dict(outfit="#6E727A", accent="#E83020", paint2="#B02A24"),
  5: dict(outfit="#4A4C54", paint2="#D06A20", boots="#3A3C42"),
  6: dict(outfit="#26262C", outfit2="#121216", paint2="#3A3A44", boots="#1E1E22"),
  7: dict(outfit="#8A5A3A", outfit2="#4A3220", boots="#6A4228"),
  8: dict(outfit="#9A2A24", outfit2="#2A2624", paint2="#C8C0B0", boots="#6A1E1A"),
  9: dict(outfit="#C8A040", outfit2="#5A4820", boots="#A88430")},
 "droideka": {
  0: dict(), 1: dict(outfit="#A8442C"), 2: dict(outfit="#4A4E58", accent="#8A8E98"), 3: dict(outfit="#B8BCC4", outfit2="#44484E", accent="#E8ECF4"),
  4: dict(outfit="#B09060", outfit2="#4A3A28", accent="#D8C8A0"), 5: dict(outfit="#26262C", outfit2="#121214", accent="#C83030"),
  6: dict(outfit="#B02A24", accent="#E8C8B0"), 7: dict(outfit="#D8DCE4", outfit2="#5A5E68", accent="#9AA4B4"),
  8: dict(outfit="#C8A040", outfit2="#3A3020", accent="#F0D890"), 9: dict(outfit="#2F5FA8", accent="#9AB8E8")},
 "commando": {
  0: dict(),
  1: dict(vest="#4C7A3C", paint2="#4C7A3C", paint3="#3A5E2E"),
  2: dict(vest="#4A4C54", paint2="#E0A020", paint3="#E0A020", accent="#4A4C54", boots="#4A4C54"),
  3: dict(vest="#7A1E1E", paint2="#7A1E1E", paint3="#4A4C54", boots="#5A1A1A"),
  4: dict(outfit="#9AA0A6", helmet="#9AA0A6", boots="#8A9096", vest="#E0A82A", paint2="#E0A82A", paint3="#6E747A", accent="#E0A82A"),
  5: dict(outfit="#2A2C34", outfit2="#16161A", helmet="#30323A", boots="#2A2C34", belt="#16161A", glove="#16161A", vest="#4A4D58", paint2="#4A4D58", paint3="#4A4D58"),
  6: dict(vest="#1E1E22", paint2="#1E1E22", paint3="#1E1E22", visor="#4AA8B8"),
  7: dict(vest="#EDEDF2", paint2="#EDEDF2", paint3="#EDEDF2"),
  8: dict(vest="#8AA4C0", paint2="#8AA4C0", paint3="#8AA4C0", outfit="#F2F4F8"),
  9: dict(outfit="#B59A5E", helmet="#B59A5E", boots="#B59A5E", vest="#8C7440", paint2="#8C7440", paint3="#8C7440")},
})
