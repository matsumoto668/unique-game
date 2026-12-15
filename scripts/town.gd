extends Control

const Week := preload("res://scripts/week.gd")
const Art := preload("res://scripts/art.gd")
const CELL := 32
const MAP_SIZE := Vector2(832, 512)
const WATER_TILES := [Week.Tile.CREEK, Week.Tile.RIVER, Week.Tile.SEA, Week.Tile.BROKEN]
const BANKS := {
	Vector2i.UP: "north", Vector2i.DOWN: "south", Vector2i.LEFT: "west", Vector2i.RIGHT: "east",
}
const BUILDINGS := {
	Week.Tile.DOOR: "farmhouse", Week.Tile.CLINIC: "clinic", Week.Tile.REST_HOUSE: "rest_house",
	Week.Tile.STORE: "store_67", Week.Tile.SEED_STALL: "seed_stall",
	Week.Tile.ANIMAL_STALL: "animal_stall", Week.Tile.FURNITURE_STALL: "furniture_stall",
}
const LAMPS := [Vector2i(1, 9), Vector2i(10, 10), Vector2i(17, 11), Vector2i(21, 10)]
const SCENERY := {
	Vector2i(1, 3): "prop.fence", Vector2i(1, 4): "prop.fence", Vector2i(1, 5): "prop.fence",
	Vector2i(2, 3): "prop.flowers", Vector2i(6, 2): "prop.shrub",
	Vector2i(1, 8): "prop.shrub", Vector2i(2, 8): "prop.flowers",
	Vector2i(8, 8): "prop.fence", Vector2i(9, 8): "prop.fence",
	Vector2i(10, 2): "prop.reeds", Vector2i(12, 5): "prop.reeds",
	Vector2i(13, 8): "prop.shrub", Vector2i(14, 8): "prop.shrub",
	Vector2i(16, 8): "prop.shrub", Vector2i(18, 8): "prop.shrub",
	Vector2i(19, 8): "prop.shrub", Vector2i(21, 8): "prop.shrub",
	Vector2i(22, 8): "prop.shrub", Vector2i(24, 8): "prop.reeds",
	Vector2i(4, 13): "prop.bench", Vector2i(5, 13): "prop.flowers",
	Vector2i(8, 13): "prop.bench", Vector2i(9, 13): "prop.flowers",
	Vector2i(16, 13): "prop.shrub", Vector2i(17, 13): "prop.bench",
	Vector2i(21, 13): "prop.boardwalk", Vector2i(22, 13): "prop.boardwalk",
	Vector2i(23, 13): "prop.boat", Vector2i(24, 12): "prop.reeds",
}

var game: Week
var player_feet := Vector2.ZERO
var elapsed := 0.0
var action := ""
var action_time := 0.0


func _ready() -> void:
	custom_minimum_size = MAP_SIZE
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	clip_contents = true


func snap() -> void:
	player_feet = _feet(game.player)
	action_time = 0.0
	queue_redraw()


func perform(id: String) -> void:
	action = id
	action_time = 0.31


func _process(delta: float) -> void:
	if game == null or not is_visible_in_tree():
		return
	elapsed += delta
	action_time = maxf(0.0, action_time - delta)
	player_feet = player_feet.move_toward(_feet(game.player), 245.0 * delta)
	queue_redraw()


func _draw() -> void:
	if game == null:
		return
	for y in Week.SIZE.y:
		for x in Week.SIZE.x:
			_ground(Vector2i(x, y))
	for y in Week.SIZE.y:
		for x in Week.SIZE.x:
			_detail(Vector2i(x, y))
	for y in Week.SIZE.y:
		for x in Week.SIZE.x:
			_object(Vector2i(x, y))
	_draw_light()
	_draw_focus()
	_draw_player()
	if game.raining():
		_draw_rain()
	draw_rect(Rect2(Vector2.ZERO, MAP_SIZE), Color("#192b22"), false, 2.0)


func _ground(at: Vector2i) -> void:
	var kind := "grass"
	match game.tile_at(at):
		Week.Tile.BORDER: kind = "border"
		Week.Tile.FIELD: kind = "field"
		Week.Tile.TILLED:
			var plot: Dictionary = game.plots.get(at, {})
			kind = "wet_soil" if game.raining() or plot.get("watered", false) else "soil"
		Week.Tile.CREEK, Week.Tile.BROKEN, Week.Tile.BRIDGE: kind = "water"
		Week.Tile.RIVER: kind = "river"
		Week.Tile.SEA: kind = "sea"
		Week.Tile.PATH:
			kind = "dirt"
			if at.x in range(2, 11) and at.y in [11, 12]:
				kind = "paving"
			elif at.x >= 20 and at.y >= 11:
				kind = "sand"
		Week.Tile.DOOR, Week.Tile.BOX: kind = "dirt"
		_:
			if at.x >= 20 and at.y >= 12:
				kind = "sand"
	var variant := (13 * at.x + 7 * at.y + at.x * at.y) % 3
	var tint := Color.WHITE
	if at.x >= 12 and at.y < 8 and kind == "grass":
		tint = Color("#b7d2b4")
	draw_texture(Art.texture("tile.%s.spring.%d" % [kind, variant]), Vector2(at * CELL), tint)


func _detail(at: Vector2i) -> void:
	var tile := game.tile_at(at)
	var origin := Vector2(at * CELL)
	if tile in WATER_TILES:
		for offset in BANKS:
			if game.tile_at(at + offset) not in WATER_TILES and game.tile_at(at + offset) != Week.Tile.BRIDGE:
				draw_texture(Art.texture("bank." + BANKS[offset]), origin)
		var wave := int(elapsed * 4.0 + at.x * 2 + at.y) % 18
		if (at.x + at.y) % 2 == 0:
			draw_rect(Rect2(origin + Vector2(6 + wave, 16), Vector2(4, 1)),
				Color(0.73, 0.92, 0.82, 0.42))
	elif tile == Week.Tile.GRASS and (at.x * 17 + at.y * 23) % 13 == 0:
		_sprite("prop.flowers", _feet(at))
	if tile == Week.Tile.PATH:
		_path_edge(at, origin, Vector2i.UP)
		_path_edge(at, origin, Vector2i.DOWN)
	if game.plots.has(at):
		var plot: Dictionary = game.plots[at]
		var phase := "sprout" if plot.growth <= 1 else "growing"
		if plot.growth == 0:
			phase = "seed"
		if plot.growth >= Week.CROP_NIGHTS[plot.crop]:
			phase = "ripe"
		_sprite("crop.%s.%s" % [Week.CROP_IDS[plot.crop], phase], _feet(at))


func _path_edge(at: Vector2i, origin: Vector2, side: Vector2i) -> void:
	var next := game.tile_at(at + side)
	if next not in [Week.Tile.GRASS, Week.Tile.WEEDS, Week.Tile.BORDER]:
		return
	var edge_y := 1.0 if side == Vector2i.UP else CELL - 2.0
	for i in 5:
		var x := (at.x * 7 + at.y * 3 + i * 9) % CELL
		draw_rect(Rect2(origin + Vector2(x, edge_y), Vector2(3 + i % 2, 1)),
			Color(0.30, 0.32, 0.15, 0.5))


func _object(at: Vector2i) -> void:
	var tile := game.tile_at(at)
	var feet := _feet(at)
	if BUILDINGS.has(tile):
		var id := "building." + str(BUILDINGS[tile])
		if tile in [Week.Tile.SEED_STALL, Week.Tile.ANIMAL_STALL, Week.Tile.FURNITURE_STALL]:
			if not game.market_open() or (tile == Week.Tile.FURNITURE_STALL and game.day != game.furniture_day):
				id += ".closed"
		elif game.minute >= 1080:
			id += ".lit"
		elif (tile == Week.Tile.CLINIC and not game.in_hours(9, 17)
			or tile == Week.Tile.REST_HOUSE and not game.in_hours(10, 17)
			or tile == Week.Tile.STORE and not game.in_hours(7, 23)):
			id += ".closed"
		var storefront := tile != Week.Tile.DOOR
		var offset := Vector2(0, 15) if storefront else Vector2.ZERO
		_sprite(id, feet + offset, 0.80 if storefront else 1.0)
	match tile:
		Week.Tile.TREE:
			var kind: String = ["banyan", "fruit", "pine"][(at.x + 2 * at.y) % 3]
			_sprite("tree.%s.spring" % kind, feet)
		Week.Tile.ROCK: _sprite("prop.rock", feet)
		Week.Tile.WEEDS: _sprite("prop.weed", feet)
		Week.Tile.BRIDGE: _sprite("prop.bridge", feet)
		Week.Tile.BROKEN: _sprite("prop.damaged_bridge", feet)
		Week.Tile.BOX: _sprite("prop.shipping_box", feet)
		Week.Tile.NOTICE: _sprite("prop.sign", feet)
		Week.Tile.CARPENTER: _actor("actor.carpenter", feet, "idle", Vector2i.DOWN, elapsed)
		Week.Tile.FISHER: _actor("actor.fisher", feet, "idle", Vector2i.LEFT, elapsed)
	if at in LAMPS:
		_sprite("prop.streetlamp", feet)
	if SCENERY.has(at):
		_sprite(SCENERY[at], feet)
	if game.minute >= Week.NIGHT:
		for monster in game.monsters:
			if monster.hp > 0 and monster.at == at:
				var animation := "warning" if monster.warning else "idle"
				_actor("creature.mudling", feet, animation, Vector2i.DOWN, elapsed)
				if monster.warning:
					draw_colored_polygon(PackedVector2Array([feet + Vector2(-4, -35),
						feet + Vector2(0, -42), feet + Vector2(4, -35)]), Color("#ffd17b"))


func _draw_light() -> void:
	if game.minute < 420:
		draw_rect(Rect2(Vector2.ZERO, MAP_SIZE), Color(0.35, 0.36, 0.63, 0.17))
	elif game.minute >= 1020:
		var blend := clampf((game.minute - 1020) / 180.0, 0.0, 1.0)
		var dusk := Color(0.94, 0.48, 0.21, 0.11).lerp(Color(0.08, 0.12, 0.34, 0.47), blend)
		draw_rect(Rect2(Vector2.ZERO, MAP_SIZE), dusk)
		if game.minute >= 1110:
			for cell in LAMPS:
				var rim := _feet(cell) + Vector2(0, -19)
				draw_circle(rim, 25.0, Color(1.0, 0.66, 0.24, 0.08))
				draw_circle(rim, 16.0, Color(1.0, 0.68, 0.28, 0.10))
				draw_circle(rim, 8.0, Color(1.0, 0.75, 0.37, 0.22))
				draw_rect(Rect2(rim - Vector2(2, 2), Vector2(4, 4)), Color("#ffe3a5"))
	if game.raining():
		draw_rect(Rect2(Vector2.ZERO, MAP_SIZE), Color(0.16, 0.32, 0.55, 0.17))


func _draw_focus() -> void:
	if not game.fishing.is_empty():
		var bobber := _feet(game.fishing.target) + Vector2(0, -11)
		draw_line(player_feet + Vector2(0, -23), bobber, Color("#e5ddbd"))
		draw_arc(bobber, 3.0 + fmod(elapsed * 6.0, 7.0), 0.0, TAU, 12,
			Color(0.66, 0.92, 0.88, 0.8), 1.0)
		if game.fishing.phase != Week.FishPhase.BITE:
			draw_rect(Rect2(bobber - Vector2(2, 2), Vector2(4, 5)), Color("#dd6a55"))
		return
	var aim := Vector2(game.front() * CELL) + Vector2(3, 3)
	draw_rect(Rect2(aim + Vector2(0, 2), Vector2(26, 26)), Color("#634b2c"), false, 2.0)
	draw_rect(Rect2(aim, Vector2(26, 26)), Color("#ffe096"), false, 2.0)


func _draw_player() -> void:
	var animation := "walk" if player_feet.distance_to(_feet(game.player)) > 0.5 else "idle"
	if action_time > 0.0:
		animation = action
	var id := "actor.player_f" if game.gender == 1 else "actor.player_m"
	_actor(id, player_feet.round(), animation, game.direction,
		0.31 - action_time if action_time > 0.0 else elapsed)


func _draw_rain() -> void:
	for i in 112:
		var x := fmod(i * 131.0 - elapsed * 105.0 + 20000.0, MAP_SIZE.x)
		var y := fmod(i * 59.0 + elapsed * 331.0, MAP_SIZE.y)
		draw_line(Vector2(x, y), Vector2(x - 3, y + 9), Color(0.72, 0.88, 0.95, 0.43), 1.0)


func _feet(at: Vector2i) -> Vector2:
	return Vector2(at * CELL) + Vector2(16, 29)


func _sprite(id: String, feet: Vector2, scale_by := 1.0) -> void:
	var texture := Art.texture(id)
	draw_texture_rect(texture, Rect2((feet - Art.anchor(id) * scale_by).round(),
		(texture.get_size() * scale_by).round()), false)


func _actor(id: String, feet: Vector2, animation: String, direction: Vector2i, frame_time: float) -> void:
	var frame := Art.frame(id, animation, direction, frame_time)
	draw_texture_rect_region(Art.texture(id), Rect2(feet - Art.anchor(id), frame.size), frame)
