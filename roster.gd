class_name Roster
extends RefCounted
## Data for the full 40-fighter roster (waves 1-4), merged into Fighter.PRESETS / Fighter.ATTACKS.
## Nine fighters (luke, vader, han, boba, yoda, maul, obiwan, quigon, ahsoka) are defined in fighter.gd;
## the other 31 are defined here from shared move templates.

# Menu order = wave order.
const ORDER := [
	# wave 1
	"luke", "vader", "yoda", "han", "boba", "chewbacca", "clone", "maul",
	# wave 2
	"obiwan", "leia", "rey", "kylo", "mace", "anakin", "ahsoka", "dooku", "grievous", "mando", "jango", "jabba",
	# wave 3
	"palpatine", "lando", "quigon", "padme", "jarjar", "greedo", "bossk", "thrawn", "cadbane", "wicket", "r2d2", "ig88",
	# wave 4
	"ventress", "revan", "grogu", "finn", "phasma", "ackbar", "fennec", "ezra",
	# wave 5
	"b1", "b2", "droideka", "commando",
]

# Final Smash: [display name, effect]. Effects: burst (big blast), beam (long multi-hit), barrage (bolt storm),
# random (Jar Jar picks one of the three).
const FS := {
	"luke": ["Force Shockwave", "burst"], "vader": ["Force Lightning Surge", "beam"], "yoda": ["Force Storm", "burst"],
	"han": ["Millennium Falcon Flyby", "barrage"], "boba": ["Rocket Barrage", "barrage"], "chewbacca": ["Bowcaster Overload", "barrage"],
	"clone": ["Gunship Fire Support", "barrage"], "maul": ["Duel of the Fates Combo", "beam"],
	"obiwan": ["Soresu Counter Burst", "burst"], "leia": ["Rebel Fleet Call-In", "barrage"], "rey": ["Force Awakening Burst", "burst"],
	"kylo": ["Unstable Overload", "burst"], "mace": ["Vaapad Frenzy", "beam"], "anakin": ["Rage Surge", "beam"],
	"ahsoka": ["Twin Saber Barrage", "beam"], "dooku": ["Lightning Storm", "beam"], "grievous": ["Four-Saber Massacre", "beam"],
	"mando": ["Darksaber Whirlwind", "burst"], "jango": ["Slave I Strike", "barrage"], "jabba": ["Sarlacc Pit Summon", "burst"],
	"palpatine": ["Unlimited Power", "beam"], "lando": ["Casino Jackpot", "barrage"], "quigon": ["Cosmic Force Drain", "burst"],
	"padme": ["Naboo Skyline Strike", "barrage"], "jarjar": ["Accidental Genius", "random"], "greedo": ["Cantina Showdown", "barrage"],
	"bossk": ["Trap Barrage", "barrage"], "thrawn": ["Strategic Brilliance", "burst"], "cadbane": ["Tri-Shot Showdown", "barrage"],
	"wicket": ["Ewok Rally", "burst"], "r2d2": ["Tool Kit Overload", "beam"], "ig88": ["Tactical Overdrive", "barrage"],
	"ventress": ["Dual Saber Storm", "beam"], "revan": ["Dual Stance Overload", "burst"], "grogu": ["Heal Wave", "burst"],
	"finn": ["Rebel Squad Rush", "barrage"], "phasma": ["Command Barrage", "barrage"], "ackbar": ["Fleet Strike", "barrage"],
	"fennec": ["Sniper Overwatch", "barrage"], "ezra": ["Lothal Rally", "burst"],
	"b1": ["Droid Army Barrage", "barrage"], "b2": ["Siege Barrage", "barrage"], "droideka": ["Destroyer Barrage", "barrage"],
	"commando": ["Delta Squad Strike", "barrage"],
}

# Three skins per fighter: [name, robe colour (optional), blade colour (optional)]. Index 0 is the default look.
const SKINS := {
	"luke": [["Farm Boy"], ["X-wing Pilot", Color(0.9, 0.5, 0.15)], ["Jedi Knight", Color(0.05, 0.05, 0.08)]],
	"vader": [["Classic"], ["Rebuilt (Anakin scars)", Color(0.35, 0.2, 0.2)], ["Rebels-era grey", Color(0.5, 0.5, 0.55)]],
	"yoda": [["Dagobah"], ["Council Robes", Color(0.7, 0.5, 0.25)], ["Clone Wars green", Color(0.35, 0.55, 0.3)]],
	"han": [["Smuggler"], ["Hoth Gear", Color(0.5, 0.55, 0.4)], ["Endor Camo", Color(0.3, 0.45, 0.25)]],
	"boba": [["Classic"], ["Mandalorian Return", Color(0.3, 0.45, 0.55)], ["Prototype Armor", Color(0.25, 0.4, 0.9)]],
	"chewbacca": [["Classic"], ["Bandolier-less", Color(0.5, 0.35, 0.18)], ["Wookiee Warrior", Color(0.35, 0.25, 0.12)]],
	"clone": [["Phase II white"], ["Captain Rex 501st", Color(0.25, 0.4, 0.85)], ["Commander Cody 212th", Color(0.9, 0.75, 0.2)]],
	"maul": [["Zabrak"], ["Cyborg legs", Color(0.2, 0.2, 0.22)], ["Savage-Opress style", Color(0.3, 0.1, 0.1)]],
	"obiwan": [["Padawan"], ["Clone Wars armor", Color(0.9, 0.9, 0.95)], ["Old Ben", Color(0.7, 0.62, 0.5)]],
	"leia": [["Hoth Gear"], ["Boushh Disguise", Color(0.6, 0.5, 0.45)], ["Endor Poncho", Color(0.4, 0.5, 0.35)]],
	"rey": [["Jakku Scavenger"], ["Resistance Fighter", Color(0.35, 0.4, 0.5)], ["Skywalker Robes", Color(0.95, 0.95, 0.95), Color(1.0, 0.9, 0.3)]],
	"kylo": [["Classic"], ["Unmasked", Color(0.2, 0.2, 0.25)], ["Ren Rage (cracked mask)", Color(0.35, 0.05, 0.05)]],
	"mace": [["Council"], ["Clone Wars", Color(0.35, 0.2, 0.4)], ["Vaapad Purple Gold", Color(0.9, 0.75, 0.2), Color(0.8, 0.3, 1.0)]],
	"anakin": [["Padawan"], ["Clone General", Color(0.25, 0.3, 0.55)], ["Mustafar (scarred)", Color(0.2, 0.1, 0.08), Color(1.0, 0.2, 0.1)]],
	"ahsoka": [["Clone Wars"], ["Rebels white sabers", Color(0.9, 0.9, 0.95)], ["Mandalorian-era", Color(0.3, 0.25, 0.2)]],
	"dooku": [["Sith Lord"], ["Duelist Cloak", Color(0.25, 0.15, 0.2)], ["Legends Armored", Color(0.4, 0.4, 0.45)]],
	"grievous": [["Cyborg original"], ["Kaleesh warrior", Color(0.45, 0.35, 0.25)], ["Pristine Droid", Color(0.95, 0.95, 0.98)]],
	"mando": [["Beskar"], ["Pre-beskar rust", Color(0.5, 0.35, 0.25)], ["Black Beskar variant", Color(0.15, 0.15, 0.18)]],
	"jango": [["Classic Blue"], ["Kamino Grey", Color(0.5, 0.5, 0.55)], ["Gold Parade", Color(0.85, 0.7, 0.2)]],
	"jabba": [["Classic"], ["Palace Throne", Color(0.5, 0.35, 0.2)], ["Tatooine Sail Barge", Color(0.35, 0.45, 0.3)]],
	"palpatine": [["Emperor"], ["Chancellor", Color(0.5, 0.1, 0.1)], ["Darth Sidious (hooded)", Color(0.03, 0.03, 0.04)]],
	"lando": [["Cloud City Administrator"], ["Smuggler", Color(0.3, 0.25, 0.2)], ["General Calrissian", Color(0.5, 0.55, 0.4)]],
	"quigon": [["Standard"], ["Meditation Robes", Color(0.7, 0.65, 0.5)], ["Naboo Mission", Color(0.3, 0.35, 0.5)]],
	"padme": [["Queen's Gown"], ["Senate Dress", Color(0.3, 0.3, 0.6)], ["Arena Outfit", Color(0.9, 0.9, 0.85)]],
	"jarjar": [["Gungan Classic"], ["Senate Outfit", Color(0.4, 0.3, 0.5)], ["Sith Jar Jar (joke)", Color(0.12, 0.1, 0.12)]],
	"greedo": [["Green"], ["Dark Green", Color(0.2, 0.35, 0.2)], ["Yellow", Color(0.8, 0.75, 0.3)]],
	"bossk": [["Classic"], ["Wookiee Hunter", Color(0.5, 0.35, 0.2)], ["Grey", Color(0.55, 0.55, 0.55)]],
	"thrawn": [["Chiss Admiral"], ["Rebels White", Color(0.95, 0.95, 0.98)], ["Heir to the Empire", Color(0.25, 0.3, 0.4)]],
	"cadbane": [["Bounty Hunter"], ["Holiday-pursuit", Color(0.5, 0.2, 0.2)], ["Duros Black", Color(0.1, 0.1, 0.12)]],
	"wicket": [["Classic"], ["Warrior Paint", Color(0.55, 0.3, 0.2)], ["Endor Chief", Color(0.35, 0.25, 0.35)]],
	"r2d2": [["Classic"], ["Astromech Blue", Color(0.3, 0.4, 0.85)], ["Gold Plated", Color(0.9, 0.75, 0.2)]],
	"ig88": [["Classic"], ["Rust", Color(0.5, 0.3, 0.2)], ["Red Alert", Color(0.7, 0.15, 0.15)]],
	"ventress": [["Nightsister"], ["Hunter", Color(0.3, 0.2, 0.15)], ["Clone Wars Dark", Color(0.08, 0.06, 0.1)]],
	"revan": [["Jedi"], ["Sith", Color(0.12, 0.08, 0.1), Color(1.0, 0.15, 0.1)], ["Masked", Color(0.35, 0.35, 0.38)]],
	"grogu": [["Beige"], ["Pram Green", Color(0.5, 0.65, 0.5)], ["Armored Bib", Color(0.6, 0.6, 0.65)]],
	"finn": [["FN-2187"], ["Resistance Jacket", Color(0.5, 0.25, 0.15)], ["Trooper Armor", Color(0.9, 0.9, 0.92)]],
	"phasma": [["Chrome"], ["Battle-worn", Color(0.55, 0.55, 0.6)], ["Gold Trim", Color(0.85, 0.75, 0.35)]],
	"ackbar": [["Admiral"], ["Calamari Outfit", Color(0.3, 0.45, 0.55)], ["Fleet Uniform", Color(0.45, 0.5, 0.4)]],
	"fennec": [["Mercenary"], ["Armored", Color(0.5, 0.5, 0.55)], ["Tatooine Desert", Color(0.75, 0.62, 0.4)]],
	"ezra": [["Padawan"], ["Rebel Hero", Color(0.7, 0.35, 0.15)], ["Jedi Knight", Color(0.9, 0.9, 0.95)]],
	"b1": [["Standard Tan"], ["Security Red"], ["Pilot Blue"]],
	"b2": [["Gunmetal"], ["Geonosis Bronze"], ["Chrome Silver"]],
	"droideka": [["Standard Bronze"], ["Rust Red"], ["Gunmetal"]],
	"commando": [["Delta-38 Boss"], ["Delta-40 Fixer"], ["Delta-62 Scorch"]],
}

static var _presets := {}
static var _attacks := {}

static func presets() -> Dictionary:
	if _presets.is_empty():
		_presets = _build_presets()
	return _presets

static func attacks() -> Dictionary:
	if _attacks.is_empty():
		_attacks = _build_attacks()
	return _attacks

# ---------------------------------------------------------------- helpers
static func _p(name: String, weight: float, run: float, air: float, color: Color, skin: Color,
		weapon: String, special: String, down: String, extra := {}) -> Dictionary:
	var d := {"name": name, "weight": weight, "run": run, "air": air, "color": color, "skin": skin,
		"weapon": weapon, "special": special, "down_special": down}
	d.merge(extra, true)
	return d

static func _a(startup: int, active: int, endlag: int, damage: float, base: float, scl: float, angle: float,
		offset: Vector2, size: Vector2, force := 0.0, extra := {}) -> Dictionary:
	var d := {"startup": startup, "active": active, "endlag": endlag, "damage": damage, "base": base,
		"scale": scl, "angle": angle, "offset": offset, "size": size, "armor": false, "force": force}
	d.merge(extra, true)
	return d

static func _proj(speed: float, life: int, size: Vector2, color: Color) -> Dictionary:
	return {"speed": speed, "life": life, "size": size, "color": color}

# ---------------------------------------------------------------- fighters (31 new)
static func _build_presets() -> Dictionary:
	return {
		# wave 1
		"chewbacca": _p("Chewbacca", 150.0, 250.0, 200.0, Color(0.45, 0.3, 0.15), Color(0.45, 0.3, 0.15), "blaster", "bowcaster", "roar",
			{"scale": 1.3, "jab": "hjab", "nair": "hnair", "force_regen": 0.2, "jump": -480.0}),
		"clone": _p("Clone Trooper", 100.0, 300.0, 240.0, Color(0.9, 0.9, 0.92), Color(0.85, 0.7, 0.55), "blaster", "blaster", "jetdash",
			{"helmet": Color(0.92, 0.92, 0.95), "visor": Color(0.1, 0.1, 0.15), "force_regen": 0.25}),
		# wave 2
		"leia": _p("Leia", 92.0, 300.0, 250.0, Color(0.9, 0.9, 0.92), Color(0.95, 0.8, 0.65), "blaster", "blaster", "rally",
			{"hair": Color(0.3, 0.2, 0.12), "force_regen": 0.25}),
		"rey": _p("Rey", 95.0, 310.0, 255.0, Color(0.8, 0.75, 0.6), Color(0.9, 0.72, 0.55), "saber", "push", "recharge",
			{"blade": Color(1.0, 0.9, 0.3), "jab": "sjab", "nair": "mnair", "hair": Color(0.4, 0.28, 0.18)}),
		"kylo": _p("Kylo Ren", 118.0, 270.0, 220.0, Color(0.1, 0.1, 0.12), Color(0.9, 0.78, 0.65), "saber", "persuade", "recharge",
			{"blade": Color(1.0, 0.2, 0.1), "jab": "hjab", "hair": Color(0.1, 0.08, 0.06)}),
		"mace": _p("Mace Windu", 100.0, 300.0, 245.0, Color(0.45, 0.3, 0.5), Color(0.45, 0.3, 0.25), "saber", "push", "recharge",
			{"blade": Color(0.7, 0.3, 1.0), "jab": "ajab", "nair": "anair"}),
		"anakin": _p("Anakin", 104.0, 320.0, 255.0, Color(0.25, 0.2, 0.18), Color(0.95, 0.8, 0.65), "saber", "adash", "choke",
			{"blade": Color(0.3, 0.55, 1.0), "jab": "ajab", "hair": Color(0.45, 0.3, 0.15)}),
		"dooku": _p("Count Dooku", 96.0, 285.0, 235.0, Color(0.15, 0.1, 0.15), Color(0.88, 0.78, 0.7), "saber", "lightning", "counter",
			{"blade": Color(1.0, 0.15, 0.1), "jab": "qjab", "hair": Color(0.85, 0.85, 0.85)}),
		"grievous": _p("General Grievous", 110.0, 310.0, 240.0, Color(0.8, 0.78, 0.7), Color(0.85, 0.82, 0.72), "dual", "adash", "recharge",
			{"blade": Color(0.3, 0.9, 0.4), "jab": "ajab", "nair": "anair", "arms4": true, "scale": 1.1}),
		"mando": _p("The Mandalorian", 112.0, 285.0, 235.0, Color(0.55, 0.58, 0.62), Color(0.6, 0.6, 0.62), "blaster", "birds", "jetdash",
			{"helmet": Color(0.6, 0.62, 0.66), "visor": Color(0.05, 0.05, 0.07), "force_regen": 0.25}),
		"jango": _p("Jango Fett", 108.0, 300.0, 245.0, Color(0.3, 0.45, 0.6), Color(0.7, 0.55, 0.4), "blaster", "blaster", "jetdash",
			{"helmet": Color(0.35, 0.5, 0.65), "visor": Color(0.05, 0.05, 0.08), "force_regen": 0.3}),
		"jabba": _p("Jabba the Hutt", 190.0, 150.0, 120.0, Color(0.55, 0.5, 0.3), Color(0.8, 0.7, 0.3), "none", "tongue", "smash",
			{"scale": 1.6, "jab": "hjab", "nair": "hnair", "body": "hutt", "gravity": 1800.0, "jump": -420.0}),
		# wave 3
		"palpatine": _p("Palpatine", 88.0, 260.0, 230.0, Color(0.08, 0.08, 0.1), Color(0.7, 0.7, 0.62), "saber", "lightning", "counter",
			{"blade": Color(1.0, 0.1, 0.1), "hood": Color(0.06, 0.06, 0.08), "jab": "qjab"}),
		"lando": _p("Lando", 100.0, 310.0, 250.0, Color(0.2, 0.45, 0.75), Color(0.6, 0.42, 0.3), "blaster", "blaster", "gamble",
			{"hair": Color(0.1, 0.08, 0.06)}),
		"padme": _p("Padmé", 90.0, 320.0, 255.0, Color(0.75, 0.35, 0.5), Color(0.95, 0.8, 0.65), "blaster", "blaster", "hook",
			{"hair": Color(0.2, 0.12, 0.08), "force_regen": 0.25}),
		"jarjar": _p("Jar Jar", 95.0, 300.0, 260.0, Color(0.65, 0.55, 0.35), Color(0.7, 0.6, 0.4), "none", "clumsy", "counter",
			{"scale": 1.05, "ears": true, "gravity": 1300.0}),
		"greedo": _p("Greedo", 85.0, 300.0, 235.0, Color(0.4, 0.5, 0.35), Color(0.45, 0.6, 0.4), "blaster", "quickdraw", "recharge",
			{"force_regen": 0.3}),
		"bossk": _p("Bossk", 102.0, 285.0, 230.0, Color(0.7, 0.65, 0.45), Color(0.55, 0.6, 0.35), "blaster", "rocket", "gas",
			{"force_regen": 0.2}),
		"thrawn": _p("Thrawn", 90.0, 285.0, 235.0, Color(0.9, 0.9, 0.92), Color(0.45, 0.55, 0.85), "blaster", "ysal", "counter",
			{"hair": Color(0.05, 0.05, 0.2)}),
		"cadbane": _p("Cad Bane", 95.0, 310.0, 250.0, Color(0.4, 0.3, 0.25), Color(0.4, 0.55, 0.8), "blaster", "quickdraw", "hook",
			{"hat": Color(0.25, 0.18, 0.12), "force_regen": 0.3}),
		"wicket": _p("Wicket", 70.0, 310.0, 260.0, Color(0.5, 0.35, 0.2), Color(0.5, 0.35, 0.2), "spear", "slingshot", "recharge",
			{"scale": 0.55, "jab": "sjab", "gravity": 1200.0, "hood": Color(0.6, 0.2, 0.2)}),
		"r2d2": _p("R2-D2", 96.0, 260.0, 230.0, Color(0.85, 0.88, 0.95), Color(0.2, 0.35, 0.7), "none", "zap", "recharge",
			{"scale": 0.6, "body": "droid", "jab": "yjab", "nair": "ynair"}),
		"ig88": _p("IG-88", 120.0, 260.0, 215.0, Color(0.45, 0.47, 0.5), Color(0.5, 0.52, 0.55), "blaster", "chain", "recharge",
			{"helmet": Color(0.5, 0.52, 0.55), "visor": Color(0.9, 0.2, 0.1), "force_regen": 0.3}),
		# wave 4
		"ventress": _p("Asajj Ventress", 90.0, 330.0, 265.0, Color(0.2, 0.15, 0.2), Color(0.85, 0.85, 0.9), "dual", "adash", "recharge",
			{"blade": Color(1.0, 0.2, 0.15), "jab": "ajab", "nair": "anair"}),
		"revan": _p("Darth Revan", 104.0, 295.0, 240.0, Color(0.25, 0.2, 0.18), Color(0.9, 0.75, 0.6), "saber", "push", "counter",
			{"blade": Color(0.3, 0.55, 1.0), "helmet": Color(0.3, 0.3, 0.32), "visor": Color(0.9, 0.2, 0.1)}),
		"grogu": _p("Grogu", 65.0, 260.0, 260.0, Color(0.75, 0.7, 0.55), Color(0.6, 0.75, 0.5), "none", "heal", "recharge",
			{"scale": 0.45, "ears": true, "gravity": 1000.0, "max_fall": 450.0, "jab": "yjab", "nair": "ynair"}),
		"finn": _p("Finn", 100.0, 305.0, 245.0, Color(0.5, 0.3, 0.2), Color(0.45, 0.3, 0.22), "saber", "blaster", "adash",
			{"blade": Color(0.3, 0.55, 1.0), "hair": Color(0.08, 0.06, 0.05), "force_regen": 0.25}),
		"phasma": _p("Captain Phasma", 112.0, 280.0, 225.0, Color(0.8, 0.82, 0.86), Color(0.8, 0.82, 0.86), "blaster", "blaster", "smash",
			{"helmet": Color(0.82, 0.84, 0.9), "visor": Color(0.1, 0.1, 0.14), "jab": "hjab", "force_regen": 0.25}),
		"ackbar": _p("Admiral Ackbar", 98.0, 265.0, 225.0, Color(0.9, 0.9, 0.9), Color(0.88, 0.55, 0.4), "blaster", "blaster", "counter",
			{"force_regen": 0.25}),
		"fennec": _p("Fennec Shand", 92.0, 325.0, 255.0, Color(0.55, 0.4, 0.3), Color(0.9, 0.75, 0.6), "blaster", "snipe", "adash",
			{"hair": Color(0.15, 0.1, 0.08), "force_regen": 0.25}),
		"ezra": _p("Ezra Bridger", 90.0, 320.0, 260.0, Color(0.25, 0.4, 0.7), Color(0.9, 0.75, 0.6), "saber", "slingshot", "recharge",
			{"blade": Color(0.3, 0.55, 1.0), "hair": Color(0.12, 0.1, 0.2), "jab": "ajab"}),
		# wave 5
		"b1": _p("B1 Battle Droid", 78.0, 300.0, 250.0, Color(0.78, 0.70, 0.50), Color(0.78, 0.70, 0.50), "blaster", "chain", "counter",
			{"force_regen": 0.22}),
		"b2": _p("Super Battle Droid", 124.0, 255.0, 215.0, Color(0.50, 0.48, 0.45), Color(0.50, 0.48, 0.45), "blaster", "chain", "recharge",
			{"scale": 1.05, "jump": -490.0, "force_regen": 0.18}),
		"droideka": _p("Droideka", 118.0, 255.0, 175.0, Color(0.38, 0.32, 0.28), Color(0.38, 0.32, 0.28), "blaster", "chain", "counter",
			{"scale": 0.88, "jump": -440.0, "gravity": 1650.0, "force_regen": 0.2}),
		"commando": _p("Republic Commando", 100.0, 315.0, 245.0, Color(0.85, 0.85, 0.88), Color(0.85, 0.70, 0.55), "blaster", "snipe", "recharge",
			{"force_regen": 0.2}),
	}

# ---------------------------------------------------------------- shared moves
static func _build_attacks() -> Dictionary:
	var z := Vector2.ZERO
	var one := Vector2.ONE
	return {
		# jabs / aerials
		"hjab":  _a(5, 3, 12, 5.0, 40.0, 0.6, 25.0, Vector2(46, 0), Vector2(50, 34)),
		"sjab":  _a(4, 3, 9, 3.5, 30.0, 0.45, 20.0, Vector2(60, 0), Vector2(80, 24)),
		"hnair": _a(7, 10, 14, 9.0, 50.0, 0.9, 45.0, Vector2(0, 0), Vector2(90, 80)),
		"smash": _a(18, 4, 26, 15.0, 55.0, 1.0, 40.0, Vector2(50, 0), Vector2(70, 60), 10.0),
		# Force / melee specials
		"lightning": _a(12, 26, 20, 1.8, 6.0, 0.1, 25.0, Vector2(100, 0), Vector2(180, 34), 30.0, {"rehit": 4, "fx": "lightning"}),
		"zap":       _a(6, 16, 14, 1.5, 6.0, 0.1, 50.0, Vector2(40, 0), Vector2(60, 40), 15.0, {"rehit": 4, "fx": "zap"}),
		"hook":      _a(9, 3, 18, 4.0, 30.0, 0.4, 70.0, Vector2(95, 0), Vector2(130, 24), 10.0),
		"jetdash":   _a(5, 10, 18, 7.0, 40.0, 0.8, 50.0, Vector2(30, 0), Vector2(60, 50), 20.0, {"lunge": 450.0, "lift": 300.0}),
		"clumsy":    _a(8, 6, 14, 6.0, 35.0, 0.8, 45.0, Vector2(50, 0), Vector2(70, 60), 0.0, {"random": true}),
		# grabs and stuns
		"tongue": _a(10, 4, 26, 0.0, 0.0, 0.0, 0.0, Vector2(70, 0), Vector2(110, 36), 0.0, {"grab": true}),
		"roar":   _a(10, 3, 22, 0.0, 0.0, 0.0, 0.0, Vector2(0, 0), Vector2(150, 80), 20.0, {"stun": 28}),
		"gas":    _a(10, 3, 24, 0.0, 0.0, 0.0, 0.0, Vector2(60, 0), Vector2(90, 50), 25.0, {"stun": 30}),
		# ranged
		"bowcaster": _a(14, 1, 20, 11.0, 55.0, 0.8, 20.0, z, one, 25.0, {"proj": _proj(700.0, 60, Vector2(26, 10), Color(1.0, 0.8, 0.3))}),
		"snipe":     _a(12, 1, 18, 10.0, 55.0, 0.6, 12.0, z, one, 20.0, {"proj": _proj(1500.0, 60, Vector2(32, 5), Color(1.0, 0.3, 0.3))}),
		"slingshot": _a(7, 1, 12, 4.0, 25.0, 0.25, 20.0, z, one, 5.0, {"proj": _proj(900.0, 50, Vector2(10, 10), Color(0.9, 0.8, 0.5))}),
		"birds":     _a(10, 18, 24, 4.0, 30.0, 0.4, 25.0, z, one, 35.0,
			{"repeat": 6, "spread": 24.0, "proj": _proj(650.0, 70, Vector2(18, 8), Color(1.0, 0.5, 0.2))}),
		"chain":     _a(8, 20, 18, 2.5, 14.0, 0.2, 10.0, z, one, 30.0,
			{"repeat": 4, "spread": 10.0, "proj": _proj(900.0, 40, Vector2(14, 5), Color(1.0, 0.9, 0.3))}),
		# utility (no hitbox)
		"heal":   _a(10, 1, 18, 0.0, 0.0, 0.0, 0.0, z, one, 30.0, {"nohit": true, "heal": 10.0}),
		"rally":  _a(12, 1, 20, 0.0, 0.0, 0.0, 0.0, z, one, 15.0, {"nohit": true, "heal": 5.0, "refill": 25.0}),
		"gamble": _a(10, 1, 16, 0.0, 0.0, 0.0, 0.0, z, one, 0.0, {"nohit": true, "gamble": true}),
		"ysal":   _a(10, 1, 24, 0.0, 0.0, 0.0, 0.0, z, one, 10.0, {"nohit": true, "drain": 220.0}),
		# Final Smashes
		"fs_burst":   _a(12, 6, 24, 22.0, 110.0, 1.4, 50.0, z, Vector2(260, 200), 0.0, {"armor": true, "fs": true}),
		"fs_beam":    _a(14, 50, 24, 3.0, 40.0, 0.25, 25.0, Vector2(190, 0), Vector2(380, 70), 0.0,
			{"armor": true, "fs": true, "rehit": 5, "fx": "lightning"}),
		"fs_barrage": _a(10, 42, 20, 5.0, 45.0, 0.6, 20.0, z, one, 0.0,
			{"armor": true, "fs": true, "repeat": 4, "spread": 60.0, "proj": _proj(1000.0, 70, Vector2(24, 10), Color(1.0, 0.6, 0.2))}),
	}
