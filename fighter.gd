class_name Fighter
extends CharacterBody2D
## Smash-style fighter prototype (Godot 4). Frames are counted at 60 fps.
## Percent / knockback, hitstun, hitstop, double jump, stocks, shield, rolls / spot / air dodge,
## ledge grab, Force meter, recharge (Meditate), grabs + throws + pummel, Force Choke,
## projectiles + reflect, multi-hit moves, Obi-Wan's counter stance, Maul's saber-cut mechanic,
## gamepad support, procedural animation (or drop-in sprites), synthesized sound effects.

enum State { NORMAL, SHIELD, DODGE, LEDGE, BROKEN, RECHARGE, GRAB_HOLD, GRABBED, COUNTER }

@export var player_id := 1
@export var preset := "luke"
@export var skin_index := 0   # 0 = default look, 1 and 2 = alternate skins (see Roster.SKINS)
@export var spawn_point := Vector2(500, 350)
@export var blast_zone := Rect2(-150, -250, 1452, 1100)
@export var gravity := 1500.0
@export var max_fall := 700.0
@export var jump_velocity := -520.0
@export var max_jumps := 2

const KB_TO_VEL := 7.0
const FORCE_MAX := 100.0
const FS_MAX := 100.0              # Final Smash meter
const FORCE_REGEN := 0.15
const RECHARGE_RATE := 0.8
const SHIELD_MAX := 100.0
const SHIELD_DRAIN := 0.5
const SHIELD_REGEN := 0.3
const ROLL_SPEED := 380.0
const AIR_DODGE_SPEED := 350.0
const LEDGE_MAX_FRAMES := 240
const LEDGE_INVULN_FRAMES := 60
const COUNTER_FRAMES := 34          # total length of the counter stance
const COUNTER_START := 4            # parry window opens on this frame...
const COUNTER_END := 20             # ...and closes on this one
const COUNTER_COST := 20.0

const PLAYER_COLORS := [Color(1, 0.3, 0.3), Color(0.3, 0.5, 1), Color(0.3, 1, 0.4), Color(1, 0.9, 0.3)]

const KEYS := {
	1: {"left": KEY_A, "right": KEY_D, "jump": KEY_W, "down": KEY_S, "attack": KEY_J, "special": KEY_K, "shield": KEY_L},
	2: {"left": KEY_LEFT, "right": KEY_RIGHT, "jump": KEY_UP, "down": KEY_DOWN, "attack": KEY_COMMA, "special": KEY_PERIOD, "shield": KEY_SLASH},
	3: {"left": KEY_F, "right": KEY_H, "jump": KEY_T, "down": KEY_G, "attack": KEY_R, "special": KEY_Y, "shield": KEY_V},
	4: {"left": KEY_KP_4, "right": KEY_KP_6, "jump": KEY_KP_8, "down": KEY_KP_5, "attack": KEY_KP_1, "special": KEY_KP_2, "shield": KEY_KP_3},
}

# Gamepad: pad N is player N+1. Left stick or D-pad to move, A/Y jump, X attack, B special, bumpers shield.
const PAD_BUTTONS := {
	"left": [JOY_BUTTON_DPAD_LEFT], "right": [JOY_BUTTON_DPAD_RIGHT],
	"jump": [JOY_BUTTON_A, JOY_BUTTON_Y], "down": [JOY_BUTTON_DPAD_DOWN],
	"attack": [JOY_BUTTON_X], "special": [JOY_BUTTON_B],
	"shield": [JOY_BUTTON_LEFT_SHOULDER, JOY_BUTTON_RIGHT_SHOULDER],
}
const PAD_AXES := {
	"left": [JOY_AXIS_LEFT_X, -1.0], "right": [JOY_AXIS_LEFT_X, 1.0], "down": [JOY_AXIS_LEFT_Y, 1.0],
}

const BASE_PRESETS := {
	"luke":  {"name": "Luke",  "weight": 100.0, "run": 300.0, "air": 240.0, "color": Color(0.2, 0.25, 0.4),   "skin": Color(0.95, 0.8, 0.65), "blade": Color(0.3, 1.0, 0.3), "weapon": "saber",   "special": "push",    "down_special": "recharge"},
	"vader": {"name": "Vader", "weight": 128.0, "run": 220.0, "air": 180.0, "color": Color(0.18, 0.18, 0.22), "skin": Color(0.1, 0.1, 0.12),  "blade": Color(1.0, 0.15, 0.1), "weapon": "saber",  "special": "slam",    "down_special": "choke"},
	"han":   {"name": "Han",   "weight": 98.0,  "run": 310.0, "air": 250.0, "color": Color(0.85, 0.8, 0.6),   "skin": Color(0.95, 0.8, 0.65), "weapon": "blaster", "special": "blaster", "down_special": "quickdraw", "force_regen": 0.35},
	"boba":  {"name": "Boba",  "weight": 105.0, "run": 280.0, "air": 230.0, "color": Color(0.45, 0.6, 0.4),   "skin": Color(0.4, 0.5, 0.4),   "weapon": "blaster", "special": "rocket",  "down_special": "flame", "force_regen": 0.25},
	"yoda":  {"name": "Yoda",  "weight": 78.0,  "run": 330.0, "air": 300.0, "color": Color(0.65, 0.55, 0.4),  "skin": Color(0.6, 0.78, 0.45), "blade": Color(0.3, 1.0, 0.3), "weapon": "saber",
		"scale": 0.6, "gravity": 1100.0, "max_fall": 520.0, "jump": -600.0, "special": "ypush", "down_special": "recharge", "jab": "yjab", "nair": "ynair"},
	"maul":  {"name": "Maul",  "weight": 98.0,  "run": 320.0, "air": 260.0, "color": Color(0.12, 0.12, 0.12), "skin": Color(0.85, 0.15, 0.1), "blade": Color(1.0, 0.15, 0.1), "weapon": "dsaber",
		"special": "spin", "down_special": "recharge", "jab": "mjab", "nair": "mnair"},
	"obiwan": {"name": "Obi-Wan", "weight": 100.0, "run": 295.0, "air": 240.0, "color": Color(0.6, 0.5, 0.35), "skin": Color(0.95, 0.8, 0.65), "blade": Color(0.3, 0.55, 1.0), "weapon": "saber",
		"special": "push", "down_special": "counter", "hair": Color(0.6, 0.35, 0.15)},
	"quigon": {"name": "Qui-Gon", "weight": 108.0, "run": 290.0, "air": 235.0, "color": Color(0.45, 0.38, 0.28), "skin": Color(0.95, 0.8, 0.65), "blade": Color(0.3, 1.0, 0.3), "weapon": "saber",
		"special": "persuade", "down_special": "recharge", "jab": "qjab", "hair": Color(0.7, 0.6, 0.45)},
	"ahsoka": {"name": "Ahsoka", "weight": 88.0, "run": 340.0, "air": 270.0, "color": Color(0.2, 0.3, 0.45), "skin": Color(0.9, 0.55, 0.35), "blade": Color(0.85, 0.95, 1.0), "weapon": "dual",
		"special": "adash", "down_special": "recharge", "jab": "ajab", "nair": "anair"},
}

# startup/active/endlag in frames, angle in degrees above horizontal, force = meter cost.
# Optional keys: grab, choke, reflect, proj (projectile), rehit (multi-hit interval), spin, fx.
const BASE_ATTACKS := {
	"jab":  {"startup": 3,  "active": 3,  "endlag": 8,  "damage": 3.0,  "base": 30.0, "scale": 0.4, "angle": 20.0, "offset": Vector2(40, 0),   "size": Vector2(40, 30), "armor": false, "force": 0.0},
	"nair": {"startup": 5,  "active": 10, "endlag": 10, "damage": 6.0,  "base": 40.0, "scale": 0.7, "angle": 45.0, "offset": Vector2(0, 0),    "size": Vector2(80, 70), "armor": false, "force": 0.0},
	"push": {"startup": 15, "active": 4,  "endlag": 20, "damage": 8.0,  "base": 40.0, "scale": 0.9, "angle": 35.0, "offset": Vector2(60, 0),   "size": Vector2(70, 40), "armor": false, "force": 25.0, "reflect": true},
	"slam": {"startup": 20, "active": 5,  "endlag": 28, "damage": 18.0, "base": 60.0, "scale": 1.1, "angle": 45.0, "offset": Vector2(50, -10), "size": Vector2(60, 60), "armor": true,  "force": 15.0},
	"grab":  {"startup": 6,  "active": 3, "endlag": 22, "damage": 0.0, "base": 0.0, "scale": 0.0, "angle": 0.0, "offset": Vector2(36, 0), "size": Vector2(44, 44), "armor": false, "force": 0.0,  "grab": true},
	"choke": {"startup": 10, "active": 4, "endlag": 22, "damage": 0.0, "base": 0.0, "scale": 0.0, "angle": 0.0, "offset": Vector2(40, 0), "size": Vector2(50, 50), "armor": false, "force": 15.0, "grab": true, "choke": true},
	"blaster": {"startup": 8,  "active": 1, "endlag": 14, "damage": 6.0, "base": 30.0, "scale": 0.3, "angle": 15.0, "offset": Vector2.ZERO, "size": Vector2.ONE, "armor": false, "force": 10.0,
		"proj": {"speed": 800.0, "life": 50, "size": Vector2(16, 6), "color": Color(1.0, 0.5, 0.2)}},
	"rocket":  {"startup": 16, "active": 1, "endlag": 24, "damage": 9.0, "base": 50.0, "scale": 0.8, "angle": 30.0, "offset": Vector2.ZERO, "size": Vector2.ONE, "armor": false, "force": 25.0,
		"proj": {"speed": 500.0, "life": 90, "size": Vector2(22, 10), "color": Color(0.9, 0.2, 0.2)}},
	# Han Solo down special: "shoots first" - a very fast, strong bolt
	"quickdraw": {"startup": 4, "active": 1, "endlag": 10, "damage": 9.0, "base": 55.0, "scale": 0.4, "angle": 15.0, "offset": Vector2.ZERO, "size": Vector2.ONE, "armor": false, "force": 15.0,
		"proj": {"speed": 1300.0, "life": 40, "size": Vector2(16, 5), "color": Color(0.6, 0.9, 1.0)}},
	# Boba Fett down special: wrist flamethrower, short-range multi-hit
	"flame": {"startup": 8, "active": 22, "endlag": 14, "damage": 1.6, "base": 8.0, "scale": 0.1, "angle": 20.0, "offset": Vector2(55, 0), "size": Vector2(90, 40), "armor": false, "force": 25.0, "rehit": 4, "fx": "flame"},
	# Yoda: small, fast
	"yjab":  {"startup": 2, "active": 2,  "endlag": 6,  "damage": 2.5, "base": 25.0, "scale": 0.3, "angle": 20.0, "offset": Vector2(30, 0), "size": Vector2(34, 26), "armor": false, "force": 0.0},
	"ynair": {"startup": 4, "active": 9,  "endlag": 8,  "damage": 5.0, "base": 35.0, "scale": 0.6, "angle": 45.0, "offset": Vector2(0, 0),  "size": Vector2(64, 56), "armor": false, "force": 0.0},
	"ypush": {"startup": 12, "active": 4, "endlag": 16, "damage": 6.0, "base": 35.0, "scale": 0.7, "angle": 30.0, "offset": Vector2(48, 0), "size": Vector2(60, 36), "armor": false, "force": 20.0, "reflect": true},
	# Qui-Gon: long reach jab and Force Persuade (a Jedi mind-trick stun: no damage, no knockback)
	"qjab":     {"startup": 3, "active": 3, "endlag": 8, "damage": 3.5, "base": 30.0, "scale": 0.45, "angle": 20.0, "offset": Vector2(48, 0), "size": Vector2(56, 28), "armor": false, "force": 0.0},
	"persuade": {"startup": 14, "active": 3, "endlag": 24, "damage": 0.0, "base": 0.0, "scale": 0.0, "angle": 0.0, "offset": Vector2(70, 0), "size": Vector2(80, 40), "armor": false, "force": 25.0, "stun": 45},
	# Ahsoka: fast reverse-grip duelist with a lunging Force Dash
	"ajab":  {"startup": 2, "active": 3, "endlag": 6, "damage": 2.5, "base": 25.0, "scale": 0.3, "angle": 20.0, "offset": Vector2(36, 0), "size": Vector2(44, 26), "armor": false, "force": 0.0},
	"anair": {"startup": 4, "active": 12, "endlag": 10, "damage": 2.0, "base": 10.0, "scale": 0.15, "angle": 55.0, "offset": Vector2(0, 0), "size": Vector2(90, 60), "armor": false, "force": 0.0, "rehit": 4, "spin": true},
	"adash": {"startup": 6, "active": 8, "endlag": 18, "damage": 7.0, "base": 40.0, "scale": 0.8, "angle": 35.0, "offset": Vector2(40, 0), "size": Vector2(70, 40), "armor": false, "force": 15.0, "lunge": 520.0},
	# Maul: double-blade, multi-hit spin
	"mjab":  {"startup": 3, "active": 3,  "endlag": 7,  "damage": 3.0, "base": 28.0, "scale": 0.4, "angle": 25.0, "offset": Vector2(46, 0), "size": Vector2(56, 26), "armor": false, "force": 0.0},
	"mnair": {"startup": 5, "active": 10, "endlag": 10, "damage": 7.0, "base": 40.0, "scale": 0.75, "angle": 45.0, "offset": Vector2(0, 0), "size": Vector2(130, 50), "armor": false, "force": 0.0},
	"spin":  {"startup": 6, "active": 20, "endlag": 16, "damage": 2.5, "base": 12.0, "scale": 0.15, "angle": 65.0, "offset": Vector2(0, 0), "size": Vector2(120, 60), "armor": false, "force": 15.0, "rehit": 5, "spin": true},
	# Maul after his saber is cut in half: one blade, shorter reach, lighter hits
	"cjab":    {"startup": 3, "active": 3, "endlag": 7,  "damage": 2.5, "base": 25.0, "scale": 0.35, "angle": 25.0, "offset": Vector2(36, 0), "size": Vector2(40, 24), "armor": false, "force": 0.0},
	"cnair":   {"startup": 5, "active": 9, "endlag": 10, "damage": 5.0, "base": 35.0, "scale": 0.65, "angle": 45.0, "offset": Vector2(0, 0),  "size": Vector2(84, 60), "armor": false, "force": 0.0},
	"cslash":  {"startup": 8, "active": 4, "endlag": 14, "damage": 7.0, "base": 40.0, "scale": 0.8,  "angle": 40.0, "offset": Vector2(50, 0), "size": Vector2(60, 36), "armor": false, "force": 10.0},
}

const THROWS := {
	"fthrow": {"damage": 8.0,  "base": 60.0, "scale": 0.8, "angle": 40.0},
	"bthrow": {"damage": 10.0, "base": 55.0, "scale": 0.9, "angle": 40.0},
	"dthrow": {"damage": 6.0,  "base": 50.0, "scale": 0.6, "angle": 80.0},
}

# Obi-Wan's riposte. It is a blade attack, so it can also cut Maul's saber in half.
const COUNTER_HIT := {"damage": 9.0, "base": 55.0, "scale": 1.0, "angle": 40.0, "blade": true}

# Attacks that count as "blade" attacks when the fighter is holding a lightsaber.
const BLADE_ATTACKS := ["jab", "nair", "slam", "yjab", "ynair", "mjab", "mnair", "spin", "cjab", "cnair", "cslash", "qjab", "ajab", "anair", "adash", "hjab", "sjab", "hnair"]
# Replacements once Maul's saber is cut in half.
const CUT_SWAPS := {"mjab": "cjab", "mnair": "cnair", "spin": "cslash"}

# Stage-controlled: how fast fighters accelerate / stop on the ground (low = icy).
static var ground_accel := 3000.0
static var sprite_cache := {}
# The full roster: the nine fighters defined above plus the 31 defined in roster.gd.
static var PRESETS: Dictionary = _merged(BASE_PRESETS, Roster.presets())
static var ATTACKS: Dictionary = _merged(BASE_ATTACKS, Roster.attacks())

var percent := 0.0
var stocks := 3
var weight := 100.0
var run_speed := 300.0
var air_speed := 240.0
var special_move := "push"
var down_special := "recharge"
var jab_move := "jab"
var nair_move := "nair"
var force_regen := FORCE_REGEN

var state := State.NORMAL
var state_frames := 0
var facing := 1
var jumps_left := 2
var hitstun := 0
var hitstop := 0
var invuln := 0
var force := FORCE_MAX
var shield_hp := SHIELD_MAX
var air_dodge_used := false
var dodge_vel := Vector2.ZERO
var dodge_air := false
var ledge_cd := 0
var ledge_side := 0
var ledge_pos := Vector2.ZERO
var ledge_node: Node = null

var grab_target: Fighter = null
var grabber: Fighter = null
var grab_choke := false
var pummel_cd := 0

var saber_cut := false
var fs_meter := 0.0   # Final Smash meter: fills as you deal and take damage
var fs_flash := 0
var fs_name := ""
var frozen := false   # carbon-frozen (visual flag for the Cloud City hazard)
var cut_flash := 0
var anim_t := 0.0

var current_attack := {}
var attack_frames := 0
var hit_targets: Array = []
var hit_active := false
var hitbox: Area2D
var p := ""

static func _merged(base: Dictionary, extra: Dictionary) -> Dictionary:
	var d := base.duplicate()
	d.merge(extra, true)
	return d

static func setup_inputs(pid: int) -> void:
	var prefix := "p%d_" % pid
	var pad := pid - 1
	for action in KEYS[pid]:
		var name: String = prefix + action
		if InputMap.has_action(name):
			continue
		InputMap.add_action(name, 0.4)
		var ev := InputEventKey.new()
		ev.device = -1
		ev.physical_keycode = KEYS[pid][action]
		InputMap.action_add_event(name, ev)
		for b in PAD_BUTTONS.get(action, []):
			var jb := InputEventJoypadButton.new()
			jb.device = pad
			jb.button_index = b
			InputMap.action_add_event(name, jb)
		if PAD_AXES.has(action):
			var jm := InputEventJoypadMotion.new()
			jm.device = pad
			jm.axis = PAD_AXES[action][0]
			jm.axis_value = PAD_AXES[action][1]
			InputMap.action_add_event(name, jm)

## Optional real art: drop a 64x64 PNG at res://sprites/<preset>.png (e.g. luke.png, obiwan.png)
## and it replaces the procedural figure for that character. Sprites should face right.
static func get_sprite(id: String) -> Texture2D:
	if not sprite_cache.has(id):
		var path := "res://sprites/%s.png" % id
		sprite_cache[id] = load(path) if ResourceLoader.exists(path) else null
	return sprite_cache[id]

func _ready() -> void:
	p = "p%d_" % player_id
	setup_inputs(player_id)
	add_to_group("fighters")
	var cfg: Dictionary = PRESETS[preset]
	weight = cfg.weight
	run_speed = cfg.run
	air_speed = cfg.air
	special_move = cfg.special
	down_special = cfg.down_special
	jab_move = cfg.get("jab", "jab")
	nair_move = cfg.get("nair", "nair")
	force_regen = cfg.get("force_regen", FORCE_REGEN)
	gravity = cfg.get("gravity", gravity)
	max_fall = cfg.get("max_fall", max_fall)
	jump_velocity = cfg.get("jump", jump_velocity)
	var sc: float = cfg.get("scale", 1.0)
	collision_layer = 2   # fighters
	collision_mask = 1    # stage only
	var col := CollisionShape2D.new()
	var rect := RectangleShape2D.new()
	rect.size = Vector2(32, 64) * sc
	col.shape = rect
	add_child(col)
	hitbox = Area2D.new()
	hitbox.collision_layer = 0
	hitbox.collision_mask = 6   # fighters (2) + projectiles (4)
	hitbox.monitoring = false
	var hcol := CollisionShape2D.new()
	hcol.shape = RectangleShape2D.new()
	hitbox.add_child(hcol)
	add_child(hitbox)
	position = spawn_point

func _weapon_type() -> String:
	var w: String = PRESETS[preset].get("weapon", "saber")
	if saber_cut and w == "dsaber":
		return "saber"
	return w

func _physics_process(delta: float) -> void:
	if hitstop > 0:       # hitstop: freeze everything, keep velocity
		hitstop -= 1
		queue_redraw()
		return

	anim_t += 1.0
	cut_flash = max(cut_flash - 1, 0)
	fs_flash = max(fs_flash - 1, 0)
	var dir := Input.get_axis(p + "left", p + "right")
	var down := Input.is_action_pressed(p + "down")

	ledge_cd = max(ledge_cd - 1, 0)
	invuln = max(invuln - 1, 0)
	pummel_cd = max(pummel_cd - 1, 0)
	force = min(FORCE_MAX, force + force_regen)
	if state != State.SHIELD:
		shield_hp = min(SHIELD_MAX, shield_hp + SHIELD_REGEN)

	if is_on_floor() and velocity.y >= 0.0:
		jumps_left = max_jumps
		air_dodge_used = false

	var no_gravity := state == State.LEDGE or state == State.GRABBED or (state == State.DODGE and dodge_air)
	if not no_gravity and not is_on_floor():
		velocity.y = min(velocity.y + gravity * delta, max_fall)

	match state:
		State.NORMAL:    _state_normal(dir, down, delta)
		State.SHIELD:    _state_shield(delta)
		State.DODGE:     _state_dodge()
		State.LEDGE:     _state_ledge(down)
		State.BROKEN:    _state_broken(delta)
		State.RECHARGE:  _state_recharge(delta)
		State.GRAB_HOLD: _state_grab_hold(down, delta)
		State.GRABBED:   _state_grabbed()
		State.COUNTER:   _state_counter(delta)

	if state != State.LEDGE and state != State.GRABBED:
		move_and_slide()
		_separate()
	_check_blast_zone()
	queue_redraw()

## Soft push so fighters can't stand inside each other.
func _separate() -> void:
	for o in get_tree().get_nodes_in_group("fighters"):
		if o == self or not (o is Fighter):
			continue
		var other: Fighter = o
		if state == State.GRAB_HOLD or state == State.GRABBED or state == State.LEDGE:
			return
		if other.state == State.GRAB_HOLD or other.state == State.GRABBED or other.state == State.LEDGE:
			continue
		var d := global_position.x - other.global_position.x
		if absf(d) < 26.0 and absf(global_position.y - other.global_position.y) < 44.0:
			var s := 1.0 if d > 0.0 else -1.0
			if d == 0.0:
				s = 1.0 if player_id > other.player_id else -1.0
			global_position.x += s * 1.2

# ---------------------------------------------------------------- NORMAL
func _state_normal(dir: float, down: bool, delta: float) -> void:
	var attacking := not current_attack.is_empty()
	if hitstun > 0:
		hitstun -= 1
		if hitstun == 0:
			frozen = false
	else:
		if not attacking and dir != 0.0:
			facing = int(sign(dir))
		# lunging attacks (Ahsoka's Force Dash) keep their momentum while the hitbox is out
		var lunging: bool = attacking and current_attack.has("lunge") \
			and attack_frames >= int(current_attack.startup) \
			and attack_frames <= int(current_attack.startup) + int(current_attack.active)
		if is_on_floor():
			var target := 0.0 if attacking else dir * run_speed
			if not lunging:
				velocity.x = move_toward(velocity.x, target, ground_accel * delta)
		elif not lunging:
			velocity.x = move_toward(velocity.x, dir * air_speed, 1200.0 * delta)

		if not attacking:
			if Input.is_action_pressed(p + "shield") and is_on_floor():
				state = State.SHIELD
				velocity.x = 0.0
				return
			if Input.is_action_just_pressed(p + "shield") and not is_on_floor() and not air_dodge_used:
				air_dodge_used = true
				_start_dodge(Vector2(dir, 1.0 if down else 0.0).normalized() * AIR_DODGE_SPEED, 24, 20, true)
				return
			if Input.is_action_just_pressed(p + "jump") and jumps_left > 0:
				velocity.y = jump_velocity
				jumps_left -= 1
			elif Input.is_action_just_pressed(p + "attack"):
				_start_attack(jab_move if is_on_floor() else nair_move)
			elif Input.is_action_just_pressed(p + "special"):
				if down:
					_use_down_special()
				else:
					_start_attack(special_move)
			if not is_on_floor() and velocity.y > 0.0 and ledge_cd == 0:
				_try_grab_ledge()

	if not current_attack.is_empty():
		_update_attack()

func _use_down_special() -> void:
	if down_special == "recharge":
		if is_on_floor() and force < FORCE_MAX - 1.0:
			state = State.RECHARGE
			velocity.x = 0.0
	elif down_special == "counter":
		if is_on_floor() and force >= COUNTER_COST:
			force -= COUNTER_COST
			state = State.COUNTER
			state_frames = COUNTER_FRAMES
			velocity.x = 0.0
	else:
		_start_attack(down_special)

func _state_recharge(delta: float) -> void:
	velocity.x = move_toward(velocity.x, 0.0, ground_accel * delta)
	force = min(FORCE_MAX, force + RECHARGE_RATE)
	if not Input.is_action_pressed(p + "special") or force >= FORCE_MAX or not is_on_floor():
		state = State.NORMAL

# ---------------------------------------------------------------- COUNTER (Obi-Wan)
func _state_counter(delta: float) -> void:
	state_frames -= 1
	velocity.x = move_toward(velocity.x, 0.0, ground_accel * delta)
	if state_frames <= 0:
		state = State.NORMAL

func _counter_window() -> bool:
	var elapsed := COUNTER_FRAMES - state_frames
	return state == State.COUNTER and elapsed >= COUNTER_START and elapsed <= COUNTER_END

func _riposte(attacker: Fighter) -> void:
	SFX.play(get_parent(), "counter", -4.0)
	state = State.NORMAL
	invuln = 12
	hitstop = 8
	force = min(FORCE_MAX, force + 10.0)
	if attacker != null and is_instance_valid(attacker):
		var d := 1 if attacker.global_position.x >= global_position.x else -1
		facing = d
		attacker.take_hit(COUNTER_HIT, d)   # no attacker passed, so counters can't chain forever

# ---------------------------------------------------------------- SHIELD / DODGE
func _state_shield(delta: float) -> void:
	velocity.x = move_toward(velocity.x, 0.0, ground_accel * delta)
	shield_hp -= SHIELD_DRAIN
	if shield_hp <= 0.0:
		_break_shield()
		return
	if not Input.is_action_pressed(p + "shield") or not is_on_floor():
		state = State.NORMAL
		return
	if Input.is_action_just_pressed(p + "special") and fs_meter >= FS_MAX:
		_fire_final_smash()   # shield + special with a full meter
		return
	if Input.is_action_just_pressed(p + "attack"):
		state = State.NORMAL
		_start_attack("grab")
	elif Input.is_action_just_pressed(p + "jump"):
		state = State.NORMAL
		velocity.y = jump_velocity
		jumps_left = max_jumps - 1
	elif Input.is_action_just_pressed(p + "left"):
		_start_dodge(Vector2(-ROLL_SPEED, 0), 24, 20, false)
	elif Input.is_action_just_pressed(p + "right"):
		_start_dodge(Vector2(ROLL_SPEED, 0), 24, 20, false)
	elif Input.is_action_just_pressed(p + "down"):
		_start_dodge(Vector2.ZERO, 20, 16, false)

func _start_dodge(vel: Vector2, frames: int, inv: int, air: bool) -> void:
	state = State.DODGE
	state_frames = frames
	invuln = inv
	dodge_vel = vel
	dodge_air = air

func _state_dodge() -> void:
	state_frames -= 1
	if dodge_air:
		velocity = dodge_vel
	else:
		velocity.x = dodge_vel.x
	dodge_vel *= 0.94
	if state_frames <= 0:
		state = State.NORMAL
		if dodge_air:
			velocity *= 0.3

func _break_shield() -> void:
	state = State.BROKEN
	state_frames = 150
	velocity = Vector2(0, -300)
	shield_hp = 0.0

func _state_broken(delta: float) -> void:
	state_frames -= 1
	velocity.x = move_toward(velocity.x, 0.0, ground_accel * 0.66 * delta)
	if state_frames <= 0:
		state = State.NORMAL
		shield_hp = 50.0

# ---------------------------------------------------------------- LEDGE
func _try_grab_ledge() -> void:
	for l in get_tree().get_nodes_in_group("ledges"):
		var occ = l.get_meta("occupant", null)
		if occ != null and is_instance_valid(occ) and occ != self:
			continue
		var rel: Vector2 = global_position - l.global_position
		if abs(rel.x) < 40.0 and rel.y > 0.0 and rel.y < 60.0:
			state = State.LEDGE
			state_frames = LEDGE_MAX_FRAMES
			ledge_side = int(l.get_meta("side"))
			ledge_pos = l.global_position
			ledge_node = l
			l.set_meta("occupant", self)
			velocity = Vector2.ZERO
			facing = -ledge_side
			jumps_left = max_jumps
			air_dodge_used = false
			return

func _leave_ledge(cooldown: int) -> void:
	if ledge_node != null and is_instance_valid(ledge_node):
		ledge_node.set_meta("occupant", null)
	ledge_node = null
	state = State.NORMAL
	ledge_cd = cooldown

func _state_ledge(down: bool) -> void:
	state_frames -= 1
	global_position = ledge_pos + Vector2(ledge_side * 16, 22)
	velocity = Vector2.ZERO
	if state_frames > LEDGE_MAX_FRAMES - LEDGE_INVULN_FRAMES:
		invuln = 2
	var inward := p + ("right" if ledge_side == -1 else "left")
	if Input.is_action_just_pressed(p + "jump"):
		_leave_ledge(30)
		velocity.y = jump_velocity
		jumps_left = max_jumps - 1
	elif Input.is_action_just_pressed(inward):
		global_position = ledge_pos + Vector2(-ledge_side * 24, -34)
		_leave_ledge(20)
		invuln = 15
	elif down or state_frames <= 0:
		_leave_ledge(30)

# ---------------------------------------------------------------- GRABS
func get_grabbed(by: Fighter) -> bool:
	if invuln > 0 or state == State.DODGE or state == State.LEDGE or state == State.GRABBED:
		return false
	_cancel_attack()
	state = State.GRABBED
	grabber = by
	state_frames = int(60 + percent)   # higher percent = longer to escape
	velocity = Vector2.ZERO
	hitstun = 0
	return true

func _begin_grab(victim: Fighter, a: Dictionary) -> void:
	_cancel_attack()
	state = State.GRAB_HOLD
	grab_target = victim
	grab_choke = a.get("choke", false)
	state_frames = 150 if grab_choke else 100
	velocity.x = 0.0

func _grab_valid() -> bool:
	return is_instance_valid(grab_target) and grab_target.state == State.GRABBED and grab_target.grabber == self

func _state_grab_hold(down: bool, delta: float) -> void:
	velocity.x = move_toward(velocity.x, 0.0, ground_accel * delta)
	state_frames -= 1
	if not _grab_valid() or state_frames <= 0:
		if _grab_valid():
			grab_target.state = State.NORMAL   # grab timed out
		grab_target = null
		state = State.NORMAL
		return
	if grab_choke and state_frames % 12 == 0:
		grab_target.percent += 1.0   # Force Choke ticks damage
	if Input.is_action_just_pressed(p + "attack") and pummel_cd == 0:
		grab_target.percent += 2.0   # pummel
		pummel_cd = 12
		grab_target.hitstop = 2
	var throw := ""
	var tdir := facing
	if Input.is_action_just_pressed(p + "left") or Input.is_action_just_pressed(p + "right"):
		var d := -1 if Input.is_action_just_pressed(p + "left") else 1
		if d == facing:
			throw = "fthrow"
		else:
			throw = "bthrow"
			tdir = -facing
	elif Input.is_action_just_pressed(p + "down"):
		throw = "dthrow"
	if throw != "":
		var victim := grab_target
		grab_target = null
		state = State.NORMAL
		facing = tdir if throw == "bthrow" else facing
		hitstop = 6
		victim.take_hit(THROWS[throw], tdir, self)

func _state_grabbed() -> void:
	state_frames -= 1
	if not is_instance_valid(grabber) or grabber.state != State.GRAB_HOLD or grabber.grab_target != self:
		state = State.NORMAL
		return
	var lift := -14.0 if grabber.grab_choke else 0.0   # choke lifts the victim
	global_position = grabber.global_position + Vector2(grabber.facing * 34, lift)
	velocity = Vector2.ZERO
	for act in ["attack", "special", "jump", "shield"]:   # button mashing escapes faster
		if Input.is_action_just_pressed(p + act):
			state_frames -= 8
	if state_frames <= 0:
		state = State.NORMAL
		invuln = 20
		velocity.x = -grabber.facing * 150.0

# ---------------------------------------------------------------- ATTACKS
func _is_blade_weapon() -> bool:
	var w := _weapon_type()
	return w == "saber" or w == "dsaber" or w == "dual"

## Instant self effects that happen on the first active frame of a move.
func _apply_self_effects(a: Dictionary) -> void:
	if a.has("lunge"):
		velocity.x = facing * float(a.lunge)
	if a.has("lift"):
		velocity.y = -float(a.lift)
	if a.has("heal"):
		percent = max(0.0, percent - float(a.heal))
	if a.has("refill"):
		force = min(FORCE_MAX, force + float(a.refill))
	if a.has("gamble"):   # Lando's Sabacc Shuffle: heal, refill Force, or lose a little
		match randi() % 3:
			0: percent = max(0.0, percent - 8.0)
			1: force = min(FORCE_MAX, force + 50.0)
			2: percent += 4.0
	if a.has("drain"):    # Thrawn's Ysalamiri Field: nearby fighters lose all their Force
		for o in get_tree().get_nodes_in_group("fighters"):
			var other: Fighter = o
			if other != self and other.global_position.distance_to(global_position) < float(a.drain):
				other.force = 0.0

func _fire_final_smash() -> void:
	var info: Array = Roster.FS.get(preset, ["Final Smash", "burst"])
	var kind: String = info[1]
	if kind == "random":
		kind = ["burst", "beam", "barrage"].pick_random()
	var a: Dictionary = ATTACKS["fs_" + kind].duplicate()
	if preset == "grogu":
		a["heal"] = 30.0
	state = State.NORMAL
	fs_meter = 0.0
	fs_flash = 120
	fs_name = info[0]
	invuln = 30
	current_attack = a
	attack_frames = 0
	hit_targets.clear()
	SFX.play(get_parent(), "cut", -4.0)

func _start_attack(name: String) -> void:
	if saber_cut and CUT_SWAPS.has(name):
		name = CUT_SWAPS[name]
	var a: Dictionary = ATTACKS[name].duplicate()
	if force < a.force:
		return   # not enough Force / ammo
	force -= a.force
	if a.has("random"):   # Jar Jar: unpredictable damage and angle
		a["damage"] = [3.0, 8.0, 16.0].pick_random()
		a["angle"] = randf_range(20.0, 80.0)
	if _is_blade_weapon() and BLADE_ATTACKS.has(name):
		a["blade"] = true   # this attack can clash with and cut a double-bladed saber
	current_attack = a
	attack_frames = 0
	hit_targets.clear()
	if a.get("fx", "") == "flame":
		SFX.play(get_parent(), "flame", -10.0)
	elif not a.has("proj") and not a.get("grab", false):
		SFX.play(get_parent(), "swing", -16.0)

func _spawn_projectile(a: Dictionary) -> void:
	var pr := Projectile.new()
	var spread: float = a.get("spread", 0.0)
	pr.setup(self, a, global_position + Vector2(facing * 28, -6.0 + randf_range(-spread, spread)))
	get_parent().add_child(pr)
	SFX.play(get_parent(), "blaster", -12.0)

func _hitstop_for(a: Dictionary) -> int:
	return clampi(int(a.damage / 3.0) + 2, 2, 12)

func _update_attack() -> void:
	var a: Dictionary = current_attack
	attack_frames += 1
	var is_proj: bool = a.has("proj")
	var active_end: int = a.startup + a.active
	hit_active = not is_proj and not a.get("nohit", false) and attack_frames > a.startup and attack_frames <= active_end
	hitbox.set_deferred("monitoring", hit_active)

	if is_proj:
		var rep: int = a.get("repeat", 0)
		if rep > 0:   # bolt storms: fire every `rep` frames through the active window
			if attack_frames >= int(a.startup) and attack_frames <= active_end and (attack_frames - int(a.startup)) % rep == 0:
				_spawn_projectile(a)
		elif attack_frames == int(a.startup):
			_spawn_projectile(a)
	if attack_frames == int(a.startup):
		_apply_self_effects(a)

	if hit_active:
		var rehit: int = a.get("rehit", 0)
		if rehit > 0 and (attack_frames - int(a.startup)) % rehit == 0:
			hit_targets.clear()   # multi-hit: allow another hit on the same target
		hitbox.position = Vector2(a.offset.x * facing, a.offset.y)
		(hitbox.get_child(0).shape as RectangleShape2D).size = a.size
		if a.get("reflect", false):
			for ar in hitbox.get_overlapping_areas():
				if ar is Projectile and ar.owner_fighter != self:
					ar.reflect(self)
		for b in hitbox.get_overlapping_bodies():
			if b == self or not (b is Fighter) or hit_targets.has(b):
				continue
			if a.get("grab", false):
				if b.get_grabbed(self):
					hit_targets.append(b)
					_begin_grab(b, a)
					return
			elif b.take_hit(a, facing, self):
				hit_targets.append(b)
				hitstop = _hitstop_for(a)
				if not a.get("fs", false):
					fs_meter = min(FS_MAX, fs_meter + a.damage * 0.9 + 1.0)
				if b.cut_flash >= 89:
					hitstop = 10   # extra-long freeze on a saber cut

	if attack_frames > active_end + a.endlag:
		_cancel_attack()

func _cancel_attack() -> void:
	current_attack = {}
	hit_active = false
	if hitbox != null:
		hitbox.set_deferred("monitoring", false)

## Maul's double-bladed saber is sliced in two when a blade attack lands while his own attack is active.
func _cut_saber(a: Dictionary, dir: int) -> void:
	saber_cut = true
	cut_flash = 90
	percent += a.damage * 0.5
	run_speed = PRESETS[preset].run * 1.1   # rage
	var d := SaberDebris.new()
	d.setup(global_position + Vector2(facing * 14, -10), Vector2(dir * 240.0, -320.0),
		PRESETS[preset].get("blade", Color(1, 0.15, 0.1)), 28.0)
	get_parent().add_child(d)
	SFX.play(get_parent(), "cut", -4.0)
	velocity = Vector2(dir * 180.0, -140.0)
	hitstun = 14
	hitstop = 10
	_cancel_attack()

## Returns true if the hit landed (or was blocked / countered), false if the target was invulnerable.
func take_hit(a: Dictionary, dir: int, attacker: Fighter = null) -> bool:
	if invuln > 0 or state == State.DODGE or state == State.LEDGE:
		return false
	if _counter_window():
		_riposte(attacker)
		return true
	if a.get("blade", false) and hit_active and not saber_cut and PRESETS[preset].get("weapon", "") == "dsaber":
		_cut_saber(a, dir)
		return true
	if state == State.SHIELD:
		shield_hp -= a.damage * 2.0
		velocity.x = dir * 120.0
		hitstop = 3
		SFX.play(get_parent(), "shield", -10.0)
		if shield_hp <= 0.0:
			_break_shield()
		return true
	# Stun attacks (Force Persuade, carbon freeze): no damage or knockback, just a long hitstun.
	if a.get("stun", 0) > 0:
		hitstun = int(a.stun)
		velocity = Vector2.ZERO
		hitstop = 4
		frozen = a.get("freeze", false)
		_cancel_attack()
		if state in [State.BROKEN, State.RECHARGE, State.GRAB_HOLD, State.GRABBED, State.COUNTER]:
			state = State.NORMAL
		SFX.play(get_parent(), "clash", -12.0)
		return true
	percent += a.damage
	fs_meter = min(FS_MAX, fs_meter + a.damage * 0.4)
	SFX.play(get_parent(), "hit", -6.0 if a.damage > 8.0 else -11.0)
	# Super armor: take the damage, ignore knockback, keep attacking.
	if not current_attack.is_empty() and current_attack.get("armor", false):
		hitstop = _hitstop_for(a)
		return true
	var kb: float = ((percent / 10.0 + percent * a.damage / 20.0) * (200.0 / (weight + 100.0)) * 1.4 + 18.0) * a.scale + a.base
	var rad := deg_to_rad(a.angle)
	velocity = Vector2(dir * cos(rad), -sin(rad)) * kb * KB_TO_VEL
	hitstun = int(kb * 0.4)
	hitstop = _hitstop_for(a)
	_cancel_attack()
	if state in [State.BROKEN, State.RECHARGE, State.GRAB_HOLD, State.GRABBED, State.COUNTER]:
		state = State.NORMAL
	return true

func _check_blast_zone() -> void:
	if blast_zone.has_point(global_position):
		return
	stocks -= 1
	SFX.play(get_parent(), "ko", -6.0)
	if ledge_node != null and is_instance_valid(ledge_node):
		ledge_node.set_meta("occupant", null)
	ledge_node = null
	percent = 0.0
	force = FORCE_MAX
	shield_hp = SHIELD_MAX
	velocity = Vector2.ZERO
	hitstun = 0
	hitstop = 0
	state = State.NORMAL
	invuln = 90
	frozen = false
	fs_meter = 0.0
	saber_cut = false                     # a new saber for a new stock
	run_speed = PRESETS[preset].run
	_cancel_attack()
	position = spawn_point
	if stocks <= 0:
		queue_free()

# ---------------------------------------------------------------- DRAW
func _fp(x: float, y: float) -> Vector2:
	return Vector2(x * facing, y)

## Weapon angle in radians: 0 = forward, positive = down, negative = up.
func _weapon_angle(wtype: String) -> float:
	var idle := 0.6
	if wtype == "dsaber":
		idle = -1.3
	elif wtype == "blaster":
		idle = 0.35
	if state == State.COUNTER:
		return -1.0   # blade held up in a guard
	if current_attack.is_empty():
		return idle + sin(anim_t * 0.08) * 0.05
	var a: Dictionary = current_attack
	if a.get("spin", false):
		return anim_t * 0.9   # spinning
	if a.has("proj") or a.get("grab", false) or a.has("fx"):
		return -0.05
	var t: float = attack_frames
	var st: float = a.startup
	var ac: float = a.active
	var en: float = a.endlag
	if t <= st:
		return lerpf(idle, -2.2, t / maxf(st, 1.0))
	elif t <= st + ac:
		return lerpf(-2.2, 1.2, (t - st) / maxf(ac, 1.0))
	return lerpf(1.2, idle, (t - st - ac) / maxf(en, 1.0))

func _draw_blade(from: Vector2, dir: Vector2, col: Color, length: float) -> void:
	var tip := from + dir * length
	draw_line(from, tip, Color(col.r, col.g, col.b, col.a * 0.35), 7.0)
	draw_line(from, tip, col.lerp(Color.WHITE, 0.7), 2.5)

func _draw_special_body(kind: String, robe: Color, skin: Color) -> void:
	var bob := sin(anim_t * 0.1) * 1.2
	if kind == "droid":   # R2-D2
		draw_line(_fp(-6, 12), _fp(-8, 30), robe.darkened(0.3), 5.0)
		draw_line(_fp(6, 12), _fp(8, 30), robe.darkened(0.3), 5.0)
		draw_rect(Rect2(-11, -16 + bob, 22, 30), robe)
		draw_rect(Rect2(-11, -2 + bob, 22, 6), skin)
		draw_circle(Vector2(0, -16 + bob), 11.0, robe)
		draw_circle(_fp(4, -18 + bob), 3.0, Color(0.1, 0.1, 0.15))
	elif kind == "hutt":  # Jabba
		draw_line(_fp(-20, 24), _fp(-36, 30), robe.darkened(0.2), 8.0)
		draw_circle(Vector2(0, 10 + bob), 26.0, robe)
		draw_circle(_fp(14, -14 + bob), 14.0, robe.lightened(0.1))
		draw_circle(_fp(19, -16 + bob), 3.0, skin)

func _draw_figure(cfg: Dictionary) -> void:
	var skin: Color = cfg.get("skin", Color(0.9, 0.75, 0.6))
	var robe: Color = cfg.color
	var blade: Color = cfg.get("blade", Color(0.3, 1.0, 0.3))
	var skins: Array = Roster.SKINS.get(preset, [])
	if skin_index > 0 and skin_index < skins.size():   # alternate skin: recolour robe / blade
		var sk: Array = skins[skin_index]
		if sk.size() > 1 and sk[1] != null:
			robe = sk[1]
		if sk.size() > 2 and sk[2] != null:
			blade = sk[2]
	if state == State.DODGE or invuln > 0:
		skin.a = 0.45
		robe.a = 0.45
		blade.a = 0.45
	if state == State.BROKEN:
		robe = robe.lerp(Color(1, 1, 0), 0.5)
	if hitstop > 0:
		skin = skin.lerp(Color.WHITE, 0.6)
		robe = robe.lerp(Color.WHITE, 0.6)

	var body_type: String = cfg.get("body", "humanoid")
	if body_type != "humanoid":
		_draw_special_body(body_type, robe, skin)
		return
	var wtype := _weapon_type()
	var moving := is_on_floor() and absf(velocity.x) > 20.0 and state == State.NORMAL
	var crouch := state == State.RECHARGE or state == State.SHIELD
	var air := not is_on_floor() and state != State.LEDGE and state != State.GRABBED
	var yo := 6.0 if crouch else 0.0
	var bob := 0.0 if moving else sin(anim_t * 0.08) * 1.2
	var shoulder := _fp(0, -12.0 + yo + bob)
	var head := _fp(0, -22.0 + yo + bob)
	var hip_y := 6.0 + yo
	var gait := anim_t * 0.35 * clampf(absf(velocity.x) / maxf(run_speed, 1.0), 0.4, 1.2)

	# legs
	var f1 := _fp(-6, 30)
	var f2 := _fp(6, 30)
	if state == State.LEDGE or state == State.GRABBED:
		f1 = _fp(0, 24)
		f2 = _fp(4, 27)
	elif air:
		if velocity.y < 0.0:
			f1 = _fp(6, 22)
			f2 = _fp(-4, 24)
		else:
			f1 = _fp(7, 26)
			f2 = _fp(-5, 28)
	elif crouch:
		f1 = _fp(10, 30)
		f2 = _fp(-10, 30)
	elif state == State.COUNTER:
		f1 = _fp(10, 30)    # wide guard stance
		f2 = _fp(-8, 30)
	elif moving:
		f1 = _fp(sin(gait) * 11.0, 30.0 - maxf(0.0, cos(gait)) * 6.0)
		f2 = _fp(-sin(gait) * 11.0, 30.0 - maxf(0.0, -cos(gait)) * 6.0)
	draw_line(_fp(0, hip_y), f1, robe.darkened(0.35), 5.0)
	draw_line(_fp(0, hip_y), f2, robe.darkened(0.35), 5.0)
	# torso
	draw_line(_fp(0, -14.0 + yo + bob), _fp(0, hip_y), robe, 10.0)

	# arms
	var wa := _weapon_angle(wtype)
	var hand := shoulder + Vector2(facing * cos(wa), sin(wa)) * 14.0
	var swing := sin(gait + PI) * 7.0 if moving else 0.0
	var back_hand := shoulder + _fp(-6.0 + swing, 10.0)
	var armed := not current_attack.get("grab", false)
	if state == State.LEDGE:
		hand = shoulder + _fp(10, -24)
		back_hand = shoulder + _fp(6, -24)
		armed = false
	elif state == State.GRABBED:
		hand = shoulder + _fp(-8, -14)
		back_hand = shoulder + _fp(-12, -10)
		armed = false
	elif state == State.SHIELD:
		hand = shoulder + _fp(10, 2)
		back_hand = shoulder + _fp(8, 4)
		armed = false
	elif state == State.RECHARGE:
		hand = shoulder + _fp(12, 8)
		back_hand = shoulder + _fp(-12, 8)
		armed = false
	elif state == State.GRAB_HOLD:
		hand = shoulder + _fp(16, -6 if grab_choke else 2)
		back_hand = shoulder + _fp(14, 4)
		armed = false
	elif state == State.COUNTER:
		back_hand = shoulder + _fp(8, -4)
	if wtype == "dual" and armed and state == State.NORMAL:
		var ba := wa * 0.6 + 0.5   # off-hand blade follows the main swing
		back_hand = shoulder + Vector2(facing * cos(ba), sin(ba)) * 14.0
	draw_line(shoulder, back_hand, skin, 4.0)
	draw_line(shoulder, hand, skin, 4.0)

	# weapon
	if armed:
		var d := Vector2(facing * cos(wa), sin(wa))
		match wtype:
			"saber":
				draw_line(hand - d * 4.0, hand + d * 4.0, Color(0.7, 0.7, 0.7), 4.0)
				_draw_blade(hand + d * 4.0, d, blade, 22.0 if saber_cut else 34.0)
			"dsaber":
				draw_line(hand - d * 5.0, hand + d * 5.0, Color(0.7, 0.7, 0.7), 4.0)
				_draw_blade(hand + d * 5.0, d, blade, 28.0)
				_draw_blade(hand - d * 5.0, -d, blade, 28.0)
			"dual":   # reverse grip: each blade points back along the forearm
				for h in [hand, back_hand]:
					var hv: Vector2 = h
					var rd: Vector2 = (shoulder - hv).normalized()
					draw_line(hv - rd * 3.0, hv + rd * 3.0, Color(0.7, 0.7, 0.7), 4.0)
					_draw_blade(hv + rd * 3.0, rd, blade, 22.0)
			"spear":
				draw_line(hand - d * 10.0, hand + d * 32.0, Color(0.55, 0.4, 0.25), 3.0)
				draw_circle(hand + d * 34.0, 3.0, Color(0.8, 0.8, 0.85))
			"blaster":
				draw_line(hand, hand + d * 16.0, Color(0.6, 0.6, 0.65), 4.0)
				if current_attack.has("proj") and attack_frames >= current_attack.startup and attack_frames <= current_attack.startup + 3:
					draw_circle(hand + d * 18.0, 6.0, Color(1.0, 0.7, 0.2))

	# Grievous: a second pair of arms, each holding a blade
	if cfg.get("arms4", false):
		for ang in [-0.9, 1.4]:
			var eh := shoulder + Vector2(facing * cos(wa * 0.5 + ang), sin(wa * 0.5 + ang)) * 13.0
			draw_line(shoulder, eh, skin, 3.0)
			var ed := (shoulder - eh).normalized()
			_draw_blade(eh + ed * 2.0, ed, blade, 18.0)

	# Force Lightning / R2-D2's zapper
	var fxn: String = current_attack.get("fx", "")
	if (fxn == "lightning" or fxn == "zap") and hit_active:
		var pts := PackedVector2Array()
		var reach := 150.0 if fxn == "lightning" else 50.0
		for i in 9:
			var tx := hand.x + facing * (reach * i / 8.0 + 6.0)
			var ty := hand.y + (randf() - 0.5) * 18.0 * (i / 8.0 + 0.3)
			pts.append(Vector2(tx, ty))
		draw_polyline(pts, Color(0.6, 0.8, 1.0) if fxn == "lightning" else Color(0.5, 0.9, 1.0), 2.5)

	# Boba's flamethrower
	if current_attack.get("fx", "") == "flame" and hit_active:
		var fd := Vector2(facing, 0.0)
		for i in 3:
			var flen := 60.0 + sin(anim_t * 0.9 + i) * 12.0
			var spread := 10.0 + i * 5.0
			draw_colored_polygon(PackedVector2Array([
				hand + fd * 10.0,
				hand + fd * flen + Vector2(0, -spread),
				hand + fd * flen + Vector2(0, spread),
			]), Color(1.0, 0.45 + i * 0.15, 0.1, 0.5))

	# head + character details
	draw_circle(head, 8.0, skin)
	match preset:
		"yoda":
			draw_colored_polygon(PackedVector2Array([head + Vector2(-7, -3), head + Vector2(-22, -8), head + Vector2(-7, 3)]), skin)
			draw_colored_polygon(PackedVector2Array([head + Vector2(7, -3), head + Vector2(22, -8), head + Vector2(7, 3)]), skin)
		"maul":
			var horn := Color(0.15, 0.05, 0.05)
			draw_colored_polygon(PackedVector2Array([head + Vector2(-6, -6), head + Vector2(-10, -19), head + Vector2(-1, -8)]), horn)
			draw_colored_polygon(PackedVector2Array([head + Vector2(6, -6), head + Vector2(10, -19), head + Vector2(1, -8)]), horn)
		"luke", "han":
			draw_arc(head, 8.0, PI, TAU, 10, Color(0.35, 0.25, 0.15), 3.0)
		"obiwan", "quigon":
			var hair: Color = cfg.get("hair", Color(0.6, 0.35, 0.15))
			draw_arc(head, 8.0, PI, TAU, 10, hair, 3.0)
			draw_arc(head + Vector2(0, 2), 8.0, 0.4, PI - 0.4, 8, hair, 3.0)   # beard
		"ahsoka":
			var tail: Color = skin.darkened(0.15)
			draw_line(head + _fp(-4, 0), head + _fp(-9, 18), tail, 4.0)    # lekku
			draw_line(head + _fp(-1, 2), head + _fp(-5, 22), tail, 4.0)
			draw_colored_polygon(PackedVector2Array([head + Vector2(-5, -6), head + Vector2(-6, -17), head + Vector2(0, -8)]), skin.lightened(0.2))   # montrals
			draw_colored_polygon(PackedVector2Array([head + Vector2(5, -6), head + Vector2(6, -17), head + Vector2(0, -8)]), skin.lightened(0.2))
		"boba":
			draw_rect(Rect2(head + _fp(2, -3) - Vector2(5, 2), Vector2(10, 4)), Color(0.05, 0.05, 0.05))
	var eye := Color(0.9, 0.1, 0.1) if preset == "vader" else Color.WHITE
	draw_rect(Rect2(head + _fp(3, -2) - Vector2(2, 2), Vector2(4, 4)), eye)
	# generic head options used by the roster.gd fighters
	var base_ids := ["luke", "han", "obiwan", "quigon", "yoda", "maul", "ahsoka", "boba", "vader"]
	if cfg.has("hair") and not base_ids.has(preset):
		draw_arc(head, 8.0, PI, TAU, 10, cfg.hair, 3.0)
	if cfg.get("ears", false) and preset != "yoda":
		draw_colored_polygon(PackedVector2Array([head + Vector2(-7, -3), head + Vector2(-17, -7), head + Vector2(-7, 2)]), skin)
		draw_colored_polygon(PackedVector2Array([head + Vector2(7, -3), head + Vector2(17, -7), head + Vector2(7, 2)]), skin)
	if cfg.has("hood"):
		var hc: Color = cfg.hood
		draw_colored_polygon(PackedVector2Array([head + Vector2(-9, 4), head + Vector2(0, -15), head + Vector2(9, 4)]), hc)
	if cfg.has("helmet"):
		var hm: Color = cfg.helmet
		draw_circle(head, 9.0, hm)
		if cfg.has("visor"):
			draw_rect(Rect2(head + _fp(2, -3) - Vector2(5, 2), Vector2(10, 4)), cfg.visor)
	if cfg.has("hat"):
		var ht: Color = cfg.hat
		draw_line(head + Vector2(-12, -6), head + Vector2(12, -6), ht, 3.0)
		draw_rect(Rect2(head + Vector2(-7, -16), Vector2(14, 10)), ht)

	if state == State.BROKEN:
		for i in 3:
			var ang := anim_t * 0.15 + i * 2.1
			draw_circle(head + Vector2(cos(ang) * 12.0, -14.0 + sin(ang) * 3.0), 2.5, Color(1, 0.9, 0.2))

func _draw_hud(sc: float) -> void:
	var font := ThemeDB.fallback_font
	var top := -32.0 * sc
	var tag: Color = PLAYER_COLORS[player_id - 1]
	draw_string(font, Vector2(-40, top - 30), "P%d" % player_id, HORIZONTAL_ALIGNMENT_CENTER, 80, 14, tag)
	draw_string(font, Vector2(-40, top - 20), "%d%%  x%d" % [int(percent), stocks], HORIZONTAL_ALIGNMENT_CENTER, 80, 16)
	draw_rect(Rect2(-20, top - 14, 40.0 * force / FORCE_MAX, 4), Color(0.3, 0.6, 1.0))
	if shield_hp < SHIELD_MAX:
		draw_rect(Rect2(-20, top - 9, 40.0 * shield_hp / SHIELD_MAX, 3), Color(0.3, 1.0, 0.4))
	if fs_meter > 0.0:   # Final Smash meter
		var is_ready := fs_meter >= FS_MAX
		draw_rect(Rect2(-20, top - 5, 40.0, 2), Color(0.25, 0.25, 0.25, 0.6))
		draw_rect(Rect2(-20, top - 5, 40.0 * fs_meter / FS_MAX, 2), Color(1.0, 0.85, 0.2) if is_ready else Color(0.9, 0.7, 0.2, 0.8))
	if fs_flash > 0:
		draw_string(font, Vector2(-100, top - 58), fs_name + "!", HORIZONTAL_ALIGNMENT_CENTER, 200, 14, Color(1.0, 0.85, 0.2))
	elif fs_meter >= FS_MAX:
		draw_string(font, Vector2(-60, top - 58), "FS READY", HORIZONTAL_ALIGNMENT_CENTER, 120, 12, Color(1.0, 0.85, 0.2))
	if cut_flash > 0:
		draw_string(font, Vector2(-60, top - 44), "SABER CUT!", HORIZONTAL_ALIGNMENT_CENTER, 120, 14, Color(1, 0.3, 0.2))
	if frozen:   # encased in carbonite
		draw_rect(Rect2(-22.0 * sc - 2.0, -34.0 * sc, 44.0 * sc + 4.0, 68.0 * sc), Color(0.32, 0.3, 0.28, 0.85))
		draw_rect(Rect2(-22.0 * sc - 2.0, -34.0 * sc, 44.0 * sc + 4.0, 68.0 * sc), Color(0.7, 0.65, 0.55, 0.9), false, 2.0)
	if state == State.SHIELD:
		draw_circle(Vector2.ZERO, (22.0 + shield_hp * 0.2) * sc, Color(0.4, 0.7, 1.0, 0.35))
	if state == State.RECHARGE:
		draw_arc(Vector2.ZERO, 30.0 * sc, 0.0, TAU, 24, Color(0.4, 0.8, 1.0, 0.8), 2.0)
	if state == State.COUNTER:
		var live := _counter_window()
		var col := Color(0.5, 0.75, 1.0, 0.7) if live else Color(0.5, 0.5, 0.6, 0.3)
		draw_arc(Vector2(facing * 16.0, -8.0), 26.0, 0.0, TAU, 24, col, 3.0 if live else 1.5)
	if state == State.GRAB_HOLD and grab_choke:
		draw_arc(Vector2.ZERO, 30.0, 0.0, TAU, 24, Color(0.8, 0.1, 0.1, 0.8), 2.0)
	if hit_active:
		var a: Dictionary = current_attack
		var center := Vector2(a.offset.x * facing, a.offset.y)
		draw_rect(Rect2(center - a.size / 2.0, a.size), Color(1, 0.2, 0.2, 0.25))

func _draw() -> void:
	var cfg: Dictionary = PRESETS[preset]
	var sc: float = cfg.get("scale", 1.0)
	var rot := 0.0
	if hitstun > 0:
		rot = clampf(velocity.x / 500.0, -1.0, 1.0) * 0.6
		if hitstun > 14:
			rot = anim_t * 0.5 * (1.0 if velocity.x >= 0.0 else -1.0)
	var tex := get_sprite(preset)
	if tex != null:
		var m := Color.WHITE
		if state == State.DODGE or invuln > 0:
			m = Color(1, 1, 1, 0.45)
		if hitstop > 0:
			m = Color(2, 2, 2, 1)
		draw_set_transform(Vector2.ZERO, rot, Vector2(sc * facing, sc))
		draw_texture_rect(tex, Rect2(-32, -32, 64, 64), false, m)
	else:
		draw_set_transform(Vector2.ZERO, rot, Vector2(sc, sc))
		_draw_figure(cfg)
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	_draw_hud(sc)
