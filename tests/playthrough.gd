extends SceneTree

const Main := preload("res://scenes/main.tscn")
const Week := preload("res://scripts/week.gd")
const Art := preload("res://scripts/art.gd")

var failures := 0


func _initialize() -> void:
	call_deferred("_run")


func _check(condition: bool, message: String) -> void:
	if not condition:
		failures += 1
		printerr("FAIL: ", message)


func _tap(code: Key) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = code
	event.pressed = true
	Input.parse_input_event(event)
	Input.flush_buffered_events()
	await process_frame
	var release := event.duplicate() as InputEventKey
	release.pressed = false
	Input.parse_input_event(release)
	Input.flush_buffered_events()


func _capture(file_name: String) -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty() or DisplayServer.get_name() == "headless":
		return
	await RenderingServer.frame_post_draw
	var image := root.get_texture().get_image()
	_check(image.save_png(args[0].path_join(file_name)) == OK, "capture " + file_name)


func _find_button(parent: Node, caption: String) -> Button:
	for child in parent.get_children():
		if child is Button and child.text == caption:
			return child
		var found := _find_button(child, caption)
		if found != null:
			return found
	return null


func _run() -> void:
	var app := Main.instantiate()
	app.save_path = OS.get_environment("TEMP").path_join(
		"new-moon-playthrough-%d.save" % OS.get_process_id())
	root.add_child(app)
	await process_frame
	for id in Art.INDEX:
		_check(Art.texture(id) != null, "load pixel asset " + id)
	_check(app.stage == app.Stage.TITLE, "project launches on the title screen")
	await _capture("new-moon-title.png")
	app.name_input.text = "小晴"
	app.gender_input.select(1)
	await _tap(KEY_ENTER)
	_check(app.stage == app.Stage.INTRO, "Enter starts the intro")
	for i in 5:
		_check(app.intro_index == i, "intro panel %d is shown" % i)
		await _tap(KEY_ENTER)
	_check(app.stage == app.Stage.TOWN and app.game.player_name == "小晴", "intro opens a playable town")
	_check(app.town.get_global_rect().end.x <= root.get_visible_rect().size.x, "map fits the window")
	_check(app.tool_buttons.back().get_global_rect().end.y <= root.get_visible_rect().size.y,
		"toolbar fits the window")
	await _capture("new-moon-town.png")
	await _tap(KEY_E)
	_check(app.game.visits == 1 and is_instance_valid(app.modal), "E opens Grandma's visit")
	await _tap(KEY_ESCAPE)
	for i in 12:
		await _tap(KEY_LEFT)
	for i in 3:
		await _tap(KEY_UP)
	await _tap(KEY_2)
	await _tap(KEY_SPACE)
	_check(app.game.has(Week.Moment.PLANTED) and app.game.seeds[0] == 5, "plant through the keyboard controls")
	await _tap(KEY_3)
	await _tap(KEY_SPACE)
	_check(app.game.plots[app.game.front()].watered, "water the crop through the keyboard controls")
	for i in 3:
		await _tap(KEY_UP)
	await _tap(KEY_E)
	_check(app.game.player == Week.FARM_DOOR and is_instance_valid(app.modal), "walk home and open the farmhouse")
	await _tap(KEY_1)
	_check(app.game.day == 3 and FileAccess.file_exists(app.save_path), "sleep saves day three")
	await _tap(KEY_ESCAPE)
	await _tap(KEY_2)
	_check(app.stage == app.Stage.TITLE, "pause menu returns to the title")
	var resume := _find_button(app.page, "繼續上次的日記")
	_check(resume != null and not resume.disabled, "continue is available")
	if resume != null:
		resume.pressed.emit()
	_check(app.stage == app.Stage.TOWN and app.game.day == 3, "continue restores the saved day")

	app.game.day = 5
	app.game.minute = 1240
	app.game.player = Vector2i(18, 11)
	app.game.direction = Vector2i.UP
	app.town.snap()
	app._refresh()
	await _capture("new-moon-rain.png")
	await _tap(KEY_E)
	_check(app.menu_buttons.size() == 9, "convenience-store menu exposes every item")
	var store_frame := app.menu_column.get_parent() as Control
	_check(store_frame.get_global_rect().end.y <= root.get_visible_rect().size.y,
		"all nine shop options fit the viewport")
	await _tap(KEY_1)
	_check(app.game.foods[0] == 1, "buy food through the shop menu")
	await _tap(KEY_ESCAPE)
	app.game.day = 8
	app.game.player = Week.FARM_DOOR
	app.game.direction = Vector2i.DOWN
	await _tap(KEY_TAB)
	await _tap(KEY_2)
	await _tap(KEY_E)
	await _tap(KEY_1)
	_check(app.stage == app.Stage.RECAP and app.game.goal == 2, "Monday goal appears in the recap")
	DirAccess.remove_absolute(app.save_path)
	if failures == 0:
		print("PASS: title, intro, gameplay controls, Grandma, farming, sleep, continue, store, and recap.")
	quit(1 if failures else 0)
