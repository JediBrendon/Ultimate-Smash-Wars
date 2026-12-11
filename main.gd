extends Node2D
## Attach to a Node2D named Main. Character select + stage select -> 2 to 4 player free-for-all.

const ROSTER := Roster.ORDER   # all 40 fighters, in wave order
const STAGES := ["Battlefield", "Death Star Trench", "Theed Generator (Duel of the Fates)", "Mustafar", "Hoth", "Cloud City"]
const STAGE_SPAWNS := [
	[300.0, 480.0, 660.0, 840.0],
	[300.0, 480.0, 660.0, 840.0],
	[230.0, 420.0, 730.0, 920.0],   # Theed: two floors with a pit in the middle
	[300.0, 480.0, 660.0, 840.0],
	[300.0, 480.0, 660.0, 840.0],
	[230.0, 400.0, 750.0, 920.0],   # Cloud City: floors either side of the carbon-freeze shaft
]

# --- hazard data -------------------------------------------------------------
# Death Star Trench: turbolaser blast across the screen (passes over platforms)
const HAZARD_SHOT := {
	"damage": 12.0, "base": 50.0, "scale": 0.9, "angle": 40.0, "pierce_stage": true,
	"proj": {"speed": 900.0, "life": 120, "size": Vector2(44, 14), "color": Color(1.0, 0.25, 0.15)},
}
# Theed Generator: laser gates that alternate between the two floors
const LASER_X := [336.0, 816.0]
const LASER_HIT := {"damage": 14.0, "base": 60.0, "scale": 1.0, "angle": 60.0}
# Mustafar: rising and falling lava
const LAVA_HIT := {"damage": 4.0, "base": 55.0, "scale": 0.3, "angle": 80.0}
# Cloud City: carbon freeze (a long stun with no damage) for anyone riding the platform down the shaft
const FREEZE_HIT := {"damage": 0.0, "base": 0.0, "scale": 0.0, "angle": 0.0, "stun": 120, "freeze": true}

var phase := "select"
var num_players := 2
var choice := [0, 1, 2, 3]
var skin_choice := [0, 0, 0, 0]
var ready_flags := [false, false, false, false]
var stage_idx := 0
var match_over := false
var winner_text := ""

var movers: Array = []
var t := 0.0

# trench
var hz_timer := 240
var hz_side := 1
var hz_y := 398.0
# theed
var lz_timer := 0
var lz_idx := 0
var lz_hit: Array = []
# mustafar
var lava_y := 640.0
var lava_tick := 30
var lava_rect: ColorRect = null
# hoth
var hoth_timer := 0
var wind_on := false
var wind_dir := 1
# cloud city
var cloud_platform: Node2D = null
var freeze_cd := {}

func _ready() -> void:
	for i in range(1, 5):
		Fighter.setup_inputs(i)
	Fighter.ground_accel = 3000.0
	var cam := Camera2D.new()
	cam.position = Vector2(576, 324)
	add_child(cam)

func _process(_delta: float) -> void:
	if phase == "select":
		for i in num_players:
			var pre := "p%d_" % (i + 1)
			if Input.is_action_just_pressed(pre + "left"):
				choice[i] = posmod(choice[i] - 1, ROSTER.size())
				ready_flags[i] = false
			elif Input.is_action_just_pressed(pre + "right"):
				choice[i] = posmod(choice[i] + 1, ROSTER.size())
				ready_flags[i] = false
			elif Input.is_action_just_pressed(pre + "attack"):
				ready_flags[i] = not ready_flags[i]
			elif Input.is_action_just_pressed(pre + "special"):
				skin_choice[i] = (skin_choice[i] + 1) % 3
			elif Input.is_action_just_pressed(pre + "jump"):
				choice[i] = posmod(choice[i] - 5, ROSTER.size())
				ready_flags[i] = false
			elif Input.is_action_just_pressed(pre + "down"):
				choice[i] = posmod(choice[i] + 5, ROSTER.size())
				ready_flags[i] = false
	elif not match_over:
		_check_winner()
	queue_redraw()

func _physics_process(delta: float) -> void:
	if phase != "fight":
		return
	t += delta
	for m in movers:
		var ax: Vector2 = m.get("axis", Vector2.RIGHT)
		m.body.position = m.origin + ax * (sin(t * m.speed + m.phase) * m.amp)
	if match_over:
		return
	match stage_idx:
		1: _hazard_trench()
		2: _hazard_theed()
		3: _hazard_mustafar()
		4: _hazard_hoth(delta)
		5: _hazard_cloud()

func _fighters() -> Array:
	return get_tree().get_nodes_in_group("fighters")

# ---------------------------------------------------------------- HAZARDS
func _hazard_trench() -> void:
	hz_timer -= 1
	if hz_timer == 60:   # pick the next lane and side; the warning shows for the last second
		hz_side = [-1, 1].pick_random()
		hz_y = [398.0, 300.0].pick_random()
	if hz_timer <= 0:
		var s := Projectile.new()
		var start := Vector2(-40.0 if hz_side == -1 else 1192.0, hz_y)
		s.setup_hazard(HAZARD_SHOT, start, Vector2(-hz_side * 900.0, 0.0))
		add_child(s)
		SFX.play(self, "zap", -8.0)
		hz_timer = 200 + randi() % 120

func _hazard_theed() -> void:
	lz_timer += 1
	if lz_timer >= 300:
		lz_timer = 0
		lz_idx = 1 - lz_idx
		lz_hit.clear()
	if lz_timer == 225:
		SFX.play(self, "zap", -10.0)
	if lz_timer >= 225 and lz_timer < 275:   # gate is live
		var fx: float = LASER_X[lz_idx]
		for f in _fighters():
			var fi: Fighter = f
			if absf(fi.global_position.x - fx) < 16.0 and fi.global_position.y > 150.0 and not lz_hit.has(fi):
				lz_hit.append(fi)
				fi.take_hit(LASER_HIT, 1 if fi.global_position.x >= fx else -1)

func _hazard_mustafar() -> void:
	lava_y = 522.0 + sin(t * 0.6) * 117.0   # 405 (just above the floor) .. 639
	if lava_rect != null:
		lava_rect.position.y = lava_y
		lava_rect.size.y = 700.0 - lava_y
	lava_tick -= 1
	if lava_tick <= 0:
		lava_tick = 30
		for f in _fighters():
			var fi: Fighter = f
			# only burns fighters standing / hovering near the floor, not ones already falling away
			if fi.global_position.y + 30.0 > lava_y and fi.global_position.y < 480.0:
				fi.take_hit(LAVA_HIT, 0)

func _hazard_hoth(delta: float) -> void:
	hoth_timer += 1
	if hoth_timer == 360:
		wind_dir = [-1, 1].pick_random()
	if hoth_timer >= 600:
		hoth_timer = 0
	wind_on = hoth_timer >= 360
	if wind_on:
		for f in _fighters():
			var fi: Fighter = f
			if fi.state != Fighter.State.LEDGE and fi.state != Fighter.State.GRABBED:
				fi.velocity.x += wind_dir * 500.0 * delta

## Cloud City: when the shaft platform is in its lower half, anyone standing on it is frozen in carbonite.
func _hazard_cloud() -> void:
	if cloud_platform == null:
		return
	if cloud_platform.position.y < 520.0:
		return
	for f in _fighters():
		var fi: Fighter = f
		if fi.is_on_floor() and absf(fi.global_position.x - cloud_platform.position.x) < 66.0 and fi.global_position.y > 470.0:
			if t > float(freeze_cd.get(fi, -1.0)):
				freeze_cd[fi] = t + 6.0   # re-freeze cooldown, in seconds
				fi.take_hit(FREEZE_HIT, 0)
				SFX.play(self, "zap", -10.0)

# ---------------------------------------------------------------- INPUT
func _unhandled_input(event: InputEvent) -> void:
	var k := 0
	var btn := -1
	if event is InputEventKey and event.pressed and not event.echo:
		k = event.physical_keycode
	elif event is InputEventJoypadButton and event.pressed:
		btn = event.button_index
	else:
		return
	var start := k == KEY_ENTER or btn == JOY_BUTTON_START
	var cycle := k == KEY_TAB or btn == JOY_BUTTON_BACK
	if phase == "select":
		if k == KEY_2 or k == KEY_3 or k == KEY_4:
			num_players = k - KEY_0
			ready_flags = [false, false, false, false]
		elif cycle:
			stage_idx = (stage_idx + 1) % STAGES.size()
		elif start and _all_ready():
			_start_match()
	elif match_over and start:
		get_tree().reload_current_scene()

func _all_ready() -> bool:
	for i in num_players:
		if not ready_flags[i]:
			return false
	return true

# ---------------------------------------------------------------- MATCH / STAGES
func _start_match() -> void:
	phase = "fight"
	Fighter.ground_accel = 3000.0
	match stage_idx:
		0: _build_battlefield()
		1: _build_trench()
		2: _build_theed()
		3: _build_mustafar()
		4: _build_hoth()
		5: _build_cloud()
	var spawns: Array = STAGE_SPAWNS[stage_idx]
	for i in num_players:
		var f := Fighter.new()
		f.player_id = i + 1
		f.preset = ROSTER[choice[i]]
		f.skin_index = skin_choice[i]
		f.spawn_point = Vector2(spawns[i], 380)
		add_child(f)

func _build_battlefield() -> void:
	_add_background(Color(0.12, 0.14, 0.2))
	_add_block(Vector2(576, 450), Vector2(800, 40), false, Color(0.35, 0.35, 0.4))
	_add_block(Vector2(400, 340), Vector2(160, 12), true, Color(0.5, 0.5, 0.6))
	_add_block(Vector2(750, 340), Vector2(160, 12), true, Color(0.5, 0.5, 0.6))
	_add_ledge(Vector2(176, 430), -1)
	_add_ledge(Vector2(976, 430), 1)

func _build_trench() -> void:
	_add_background(Color(0.07, 0.08, 0.11))
	for i in 12:   # trench wall panels
		var stripe := ColorRect.new()
		stripe.size = Vector2(6, 648)
		stripe.position = Vector2(i * 96 + 40, 0)
		stripe.color = Color(0.16, 0.17, 0.22)
		stripe.z_index = -9
		stripe.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(stripe)
	_add_block(Vector2(576, 450), Vector2(640, 40), false, Color(0.3, 0.32, 0.38))
	var low := _add_block(Vector2(576, 340), Vector2(120, 12), true, Color(0.5, 0.52, 0.6), true)
	movers.append({"body": low, "origin": low.position, "amp": 160.0, "speed": 1.2, "phase": 0.0})
	var high := _add_block(Vector2(576, 250), Vector2(120, 12), true, Color(0.5, 0.52, 0.6), true)
	movers.append({"body": high, "origin": high.position, "amp": 100.0, "speed": 0.9, "phase": PI})
	_add_ledge(Vector2(256, 430), -1)
	_add_ledge(Vector2(896, 430), 1)

## Duel of the Fates: two floors, a bottomless gap, and alternating laser gates.
func _build_theed() -> void:
	_add_background(Color(0.06, 0.1, 0.14))
	for i in 6:   # generator pillars
		var pillar := ColorRect.new()
		pillar.size = Vector2(18, 648)
		pillar.position = Vector2(i * 220 + 30, 0)
		pillar.color = Color(0.1, 0.16, 0.22)
		pillar.z_index = -9
		pillar.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(pillar)
	_add_block(Vector2(336, 450), Vector2(320, 40), false, Color(0.32, 0.36, 0.42))
	_add_block(Vector2(816, 450), Vector2(320, 40), false, Color(0.32, 0.36, 0.42))
	_add_block(Vector2(576, 330), Vector2(100, 12), true, Color(0.5, 0.55, 0.62))
	_add_ledge(Vector2(176, 430), -1)
	_add_ledge(Vector2(496, 430), 1)
	_add_ledge(Vector2(656, 430), -1)
	_add_ledge(Vector2(976, 430), 1)

func _build_mustafar() -> void:
	_add_background(Color(0.2, 0.05, 0.03))
	_add_block(Vector2(576, 450), Vector2(700, 40), false, Color(0.2, 0.18, 0.18))
	_add_block(Vector2(400, 340), Vector2(140, 12), true, Color(0.35, 0.3, 0.3))
	_add_block(Vector2(750, 340), Vector2(140, 12), true, Color(0.35, 0.3, 0.3))
	_add_block(Vector2(576, 250), Vector2(100, 12), true, Color(0.35, 0.3, 0.3))
	_add_ledge(Vector2(226, 430), -1)
	_add_ledge(Vector2(926, 430), 1)
	lava_rect = ColorRect.new()
	lava_rect.size = Vector2(1152, 130)
	lava_rect.position = Vector2(0, 640)
	lava_rect.color = Color(1.0, 0.35, 0.05, 0.8)
	lava_rect.z_index = 2
	lava_rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(lava_rect)

func _build_hoth() -> void:
	_add_background(Color(0.75, 0.85, 0.95))
	_add_block(Vector2(576, 450), Vector2(800, 40), false, Color(0.9, 0.94, 0.98))
	_add_block(Vector2(400, 340), Vector2(160, 12), true, Color(0.8, 0.88, 0.95))
	_add_block(Vector2(750, 340), Vector2(160, 12), true, Color(0.8, 0.88, 0.95))
	_add_ledge(Vector2(176, 430), -1)
	_add_ledge(Vector2(976, 430), 1)
	Fighter.ground_accel = 450.0   # icy floor: slow to start and slow to stop

func _build_cloud() -> void:
	_add_background(Color(0.93, 0.68, 0.45))
	var shaft := ColorRect.new()
	shaft.size = Vector2(240, 230)
	shaft.position = Vector2(456, 430)
	shaft.color = Color(0.3, 0.18, 0.14, 0.7)
	shaft.z_index = -8
	shaft.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(shaft)
	_add_block(Vector2(316, 450), Vector2(280, 40), false, Color(0.95, 0.88, 0.75))
	_add_block(Vector2(836, 450), Vector2(280, 40), false, Color(0.95, 0.88, 0.75))
	_add_block(Vector2(300, 340), Vector2(120, 12), true, Color(0.85, 0.78, 0.68))
	_add_block(Vector2(852, 340), Vector2(120, 12), true, Color(0.85, 0.78, 0.68))
	var plat := _add_block(Vector2(576, 505), Vector2(140, 12), true, Color(0.55, 0.5, 0.55), true)
	cloud_platform = plat
	movers.append({"body": plat, "origin": plat.position, "amp": 55.0, "speed": 0.8, "phase": 0.0, "axis": Vector2.DOWN})
	_add_ledge(Vector2(176, 430), -1)
	_add_ledge(Vector2(456, 430), 1)
	_add_ledge(Vector2(696, 430), -1)
	_add_ledge(Vector2(976, 430), 1)

func _check_winner() -> void:
	var alive := _fighters()
	if alive.size() > 1:
		return
	match_over = true
	if alive.size() == 1:
		var f: Fighter = alive[0]
		winner_text = "P%d (%s) wins!   Press ENTER / Start to return to select" % [f.player_id, Fighter.PRESETS[f.preset].name]
	else:
		winner_text = "Draw!   Press ENTER / Start to return to select"

func _add_background(color: Color) -> void:
	var bg := ColorRect.new()
	bg.size = Vector2(1152, 648)
	bg.color = color
	bg.z_index = -10
	bg.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(bg)

func _add_block(center: Vector2, size: Vector2, one_way: bool, color: Color, moving := false) -> PhysicsBody2D:
	var body: PhysicsBody2D
	if moving:
		body = AnimatableBody2D.new()
	else:
		body = StaticBody2D.new()
	body.position = center
	body.collision_layer = 1
	var col := CollisionShape2D.new()
	var shape := RectangleShape2D.new()
	shape.size = size
	col.shape = shape
	col.one_way_collision = one_way
	body.add_child(col)
	var vis := ColorRect.new()
	vis.size = size
	vis.position = -size / 2.0
	vis.color = color
	vis.mouse_filter = Control.MOUSE_FILTER_IGNORE
	body.add_child(vis)
	add_child(body)
	return body

func _add_ledge(pos: Vector2, side: int) -> void:
	var m := Marker2D.new()
	m.position = pos
	m.set_meta("side", side)   # -1 = left ledge, 1 = right ledge
	m.add_to_group("ledges")
	add_child(m)

# ---------------------------------------------------------------- UI / HAZARD DRAWING
func _draw() -> void:
	var font := ThemeDB.fallback_font
	if phase == "select":
		draw_string(font, Vector2(60, 70), "STAR WARS SMASH  (prototype)", HORIZONTAL_ALIGNMENT_LEFT, -1, 32)
		draw_string(font, Vector2(60, 110), "Players: %d   (press 2, 3 or 4)" % num_players, HORIZONTAL_ALIGNMENT_LEFT, -1, 20)
		draw_string(font, Vector2(60, 140), "Stage: %s   (TAB / gamepad Back to change)" % STAGES[stage_idx], HORIZONTAL_ALIGNMENT_LEFT, -1, 20)
		for i in num_players:
			var id: String = ROSTER[choice[i]]
			var cfg: Dictionary = Fighter.PRESETS[id]
			var skins: Array = Roster.SKINS.get(id, [["Default"]])
			var skin_name: String = skins[mini(skin_choice[i], skins.size() - 1)][0]
			var fs_title: String = Roster.FS.get(id, ["-"])[0]
			var status := "READY" if ready_flags[i] else "attack = ready"
			var col: Color = Fighter.PLAYER_COLORS[i]
			draw_string(font, Vector2(60, 196 + i * 48), "P%d  <  %s  >  (%d/%d)   %s" % [i + 1, cfg.name, choice[i] + 1, ROSTER.size(), status],
				HORIZONTAL_ALIGNMENT_LEFT, -1, 24, col)
			draw_string(font, Vector2(90, 216 + i * 48), "Skin: %s   |   Final Smash: %s" % [skin_name, fs_title],
				HORIZONTAL_ALIGNMENT_LEFT, -1, 14, col)
		draw_string(font, Vector2(60, 400), "ENTER / Start when everyone is ready.   special = change skin,  jump / down = skip 5 fighters", HORIZONTAL_ALIGNMENT_LEFT, -1, 20)
		draw_string(font, Vector2(60, 440), "Keyboard  P1: A D W S  J K L     P2: arrows  , . /", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		draw_string(font, Vector2(60, 462), "          P3: F H T G  R Y V     P4: numpad 4 6 8 5  1 2 3", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		draw_string(font, Vector2(60, 484), "(order: move, jump, down, attack, special, shield)", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		draw_string(font, Vector2(60, 512), "Gamepad  pad 1-4 = P1-P4: stick/D-pad move, A or Y jump, X attack, B special, bumpers shield", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		draw_string(font, Vector2(60, 540), "Down + special: every fighter has one (recharge, counter, choke, jet dash, heal, stun, ...)", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		draw_string(font, Vector2(60, 568), "Final Smash: fill the gold meter by fighting, then press shield + special.", HORIZONTAL_ALIGNMENT_LEFT, -1, 16)
		return

	match stage_idx:
		1:   # trench warning
			if not match_over and hz_timer > 0 and hz_timer <= 60 and (hz_timer / 6) % 2 == 0:
				var wx := 0.0 if hz_side == -1 else 1152.0 - 44.0
				draw_rect(Rect2(wx, hz_y - 16, 44, 32), Color(1.0, 0.2, 0.1, 0.7))
				draw_string(font, Vector2(wx, hz_y + 8), "!!", HORIZONTAL_ALIGNMENT_CENTER, 44, 22)
		2:   # laser gate: thin blinking line as a warning, thick beam when live
			var gx: float = LASER_X[lz_idx]
			if lz_timer >= 180 and lz_timer < 225 and (lz_timer / 5) % 2 == 0:
				draw_rect(Rect2(gx - 1.5, 150, 3, 300), Color(1.0, 0.3, 0.3, 0.6))
			elif lz_timer >= 225 and lz_timer < 275:
				draw_rect(Rect2(gx - 14, 150, 28, 300), Color(1.0, 0.1, 0.1, 0.3))
				draw_rect(Rect2(gx - 5, 150, 10, 300), Color(1.0, 0.5, 0.5, 0.9))
		5:   # the carbon-freeze shaft glows while the platform is low
			if cloud_platform != null and cloud_platform.position.y > 520.0:
				draw_rect(Rect2(456, 430, 240, 230), Color(1.0, 0.55, 0.2, 0.22))
		4:   # blizzard streaks
			if wind_on:
				for i in 16:
					var sx := posmod(int(i * 83.0 + t * 700.0 * wind_dir), 1152)
					var sy := float((i * 47) % 600) + 20.0
					draw_line(Vector2(sx, sy), Vector2(sx + 70.0 * wind_dir, sy), Color(1, 1, 1, 0.65), 2.0)
	if match_over:
		draw_string(font, Vector2(0, 200), winner_text, HORIZONTAL_ALIGNMENT_CENTER, 1152, 32)
