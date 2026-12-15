extends SceneTree

const Week := preload("res://scripts/week.gd")

var failures := 0


func _initialize() -> void:
	_first_week()
	_economy()
	_woodland()
	_fishing()
	_saves()
	if failures == 0:
		print("PASS: Godot first-week rules, commerce, bridge and combat, fishing, and saves.")
	quit(1 if failures else 0)


func _check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		printerr("FAIL: ", message)


func _first_week() -> void:
	var game := Week.new()
	game.start("", 1, false, 3)
	_check(game.player_name == "小安" and game.day == 2 and game.gender == 1, "default portrait and start")
	_check(game.interaction() == Week.Tile.REST_HOUSE and game.visit(), "visit Grandma at the spawn")
	_check(game.visit() and game.visits == 1, "repeat visits count once")
	game.minute = 1020
	_check(not game.visit(), "visiting hours end at 17:00")
	for i in 12:
		_check(game.step(Vector2i.LEFT), "south road connects the farm and the rest house")
	for i in 3:
		_check(game.step(Vector2i.UP), "can walk north to the farm plots")
	game.use_tool()
	var at := game.front()
	_check(game.has(Week.Moment.PLANTED) and game.seeds[0] == 5, "plant starting wheat")
	for date in range(2, 6):
		_check(game.day == date, "sleep advances to the next day")
		game.player = Vector2i(3, 6)
		game.direction = Vector2i.UP
		if not game.raining():
			game.tool = Week.Tool.WATER
			game.use_tool()
		game.sleep()
	_check(game.plots[at].growth == 4 and game.day == 6, "four wet nights including Friday rain")
	game.player = Vector2i(3, 6)
	game.direction = Vector2i.UP
	game.use_tool()
	_check(game.crops[0] == 1 and game.has(Week.Moment.HARVESTED), "harvest the wheat on Saturday")
	_check(game.ship() == 28 and game.crops[0] == 0, "ship wheat for next-day payment")
	var old_cash := game.cash
	game.sleep()
	_check(game.cash == old_cash + 28 and game.pending == 0, "income arrives in the morning")
	game.minute = 600
	_check(game.visit(3) and game.memory == 3, "record a Sunday memory")
	game.sleep()
	game.choose_goal(2)
	game.sleep()
	_check(game.finished and game.goal == 2 and game.memory == 3, "finish Monday with choices intact")


func _economy() -> void:
	for random_seed in range(16):
		var game := Week.new()
		game.start("秋月", 0, false, random_seed)
		game.sleep()
		var seeds_seen := {}
		var animals_seen := {}
		for i in 3:
			for slot in 2:
				seeds_seen[game.seed_stock[i][slot]] = true
				animals_seen[game.animal_stock[i][slot]] = true
			_check(game.seed_stock[i][0] != game.seed_stock[i][1], "two distinct seed offers")
			_check(game.animal_stock[i][0] != game.animal_stock[i][1], "two distinct animal offers")
		_check(seeds_seen.size() == 4 and animals_seen.size() == 4, "stock covers all types")
		game.minute = 539
		_check(not game.buy_seed(0), "closed at 08:59")
		game.minute = 540
		_check(game.buy_seed(0), "open at 09:00")
		game.meet_seed_vendor()
		_check(game.has(Week.Moment.MARKET), "seed stall grants the introduction")
		game.minute = 960
		_check(not game.buy_seed(0), "closed at 16:00")
		game.day = game.furniture_day
		game.minute = 540
		game.cash = 200
		_check(game.buy_furniture(0) and not game.buy_furniture(0), "buy unique furniture on its opening day")
		game.day = 5
		_check(game.meet_clerk() and not game.meet_clerk(), "convenience store delivery happens once")
		game.stamina = 40
		_check(game.eat(0) and game.stamina == 75, "food restores energy")
		game.health = 20
		_check(game.buy_medicine(1) and game.medicate(1) and game.health == 75, "clinic sells healing items")


func _woodland() -> void:
	var game := Week.new()
	game.player = Vector2i(10, 7)
	_check(not game.step(Vector2i.RIGHT) and not game.repair(), "damaged bridge blocks passage")
	game.day = 4
	game.minute = 600
	for x in [7, 9]:
		game.player = Vector2i(x, 3)
		game.direction = Vector2i.UP
		game.tool = Week.Tool.AXE
		game.use_tool()
	for x in [8, 9]:
		game.player = Vector2i(x, 5)
		game.direction = Vector2i.DOWN
		game.tool = Week.Tool.PICK
		game.use_tool()
	_check(game.wood == 8 and game.stone == 4 and game.repair(), "collect the exact bridge resources")
	_check(game.tile_at(Week.NORTH_BRIDGE) == Week.Tile.BRIDGE, "repair changes collision and appearance")
	game.player = Vector2i(10, 7)
	game.minute = 1196
	_check(game.step(Vector2i.RIGHT) and game.step(Vector2i.RIGHT), "cross at night")
	game.advance(1)
	_check(game.monsters[0].warning and game.health == 100, "mudling warns before attacking")
	game.tool = Week.Tool.SWORD
	game.use_tool()
	_check(game.health == 82, "normal mudling attack deals 18")
	game.use_tool()
	_check(game.dew == 1 and game.has(Week.Moment.FOUGHT), "mudling defeat drops moon dew")
	game.health = 1
	game.minute = 1499
	game.advance(1)
	_check(game.day == 5 and game.player == Week.FARM_DOOR and game.stamina == 65, "late rescue returns player home")


func _fishing() -> void:
	var game := Week.new()
	game.player = Vector2i(10, 4)
	game.direction = Vector2i.RIGHT
	game.tool = Week.Tool.ROD
	game.use_tool()
	game.hook()
	_check(game.fishing.phase == Week.FishPhase.ESCAPED, "early hook fails")
	game.finish_fishing()
	game.use_tool()
	for ticks in 30:
		if game.fishing.phase == Week.FishPhase.BITE:
			break
		game.fish_tick(false)
	game.hook()
	for ticks in 80:
		if game.fishing.phase >= Week.FishPhase.LANDED:
			break
		var reel: bool = game.fishing.phase == Week.FishPhase.REELING and game.fishing.ticks > 1
		reel = reel or (game.fishing.phase == Week.FishPhase.PULLING and game.fishing.ticks == 1)
		game.fish_tick(reel)
	_check(game.fishing.phase == Week.FishPhase.LANDED, "reel and release land a fish")
	game.finish_fishing()
	_check(game.has(Week.Moment.CAUGHT) and game.ship() > 0, "landed fish can be shipped")


func _saves() -> void:
	var target := OS.get_environment("TEMP").path_join("new-moon-%d.save" % OS.get_process_id())
	var game := Week.new()
	game.start("小晴", 1, true, 31)
	game.player = Week.FARM_DOOR
	game.use_tool()
	game.sleep()
	_check(game.save_to(target) == OK, "write a save")
	game.day = 8
	game.choose_goal(2)
	game.sleep()
	_check(game.save_to(target) == OK, "overwrite the save on Windows")
	var loaded := Week.new()
	_check(loaded.load_from(target), "load the save")
	_check(loaded.player_name == "小晴" and loaded.goal == 2 and loaded.gentle and loaded.finished,
		"save restores choices and completion")
	_check(loaded.land == game.land and loaded.plots == game.plots and loaded.rng.state == game.rng.state,
		"save restores map, crops and RNG")
	var file := FileAccess.open(target, FileAccess.WRITE)
	if file != null:
		file.store_string("invalid")
		file.close()
		_check(not loaded.load_from(target) and loaded.finished, "bad saves leave live state intact")
	DirAccess.remove_absolute(target)
