extends Control

const Week := preload("res://scripts/week.gd")
const Story := preload("res://scripts/story.gd")
const Art := preload("res://scripts/art.gd")
const Town := preload("res://scripts/town.gd")
const Ui := preload("res://scripts/interface.gd")

enum Stage { TITLE, INTRO, TOWN, RECAP }
const SAVE_PATH := "user://first_week.save"
const DIRECTIONS := {
	KEY_UP: Vector2i.UP, KEY_W: Vector2i.UP, KEY_DOWN: Vector2i.DOWN, KEY_S: Vector2i.DOWN,
	KEY_LEFT: Vector2i.LEFT, KEY_A: Vector2i.LEFT, KEY_RIGHT: Vector2i.RIGHT, KEY_D: Vector2i.RIGHT,
}
const TARGET_NAMES := {
	Week.Tile.DOOR: "農舍", Week.Tile.BOX: "出貨箱", Week.Tile.NOTICE: "廣場公告欄",
	Week.Tile.SEED_STALL: "春枝的種子攤", Week.Tile.ANIMAL_STALL: "動物攤",
	Week.Tile.FURNITURE_STALL: "家具攤", Week.Tile.CLINIC: "診所",
	Week.Tile.REST_HOUSE: "阿嫲的休養小屋", Week.Tile.STORE: "six-seven",
	Week.Tile.FISHER: "漁夫", Week.Tile.CARPENTER: "明珠和北木橋",
}
const FISH_HINTS := {
	Week.FishPhase.WAITING: "浮標輕輕晃動，先等一下。",
	Week.FishPhase.NIBBLE: "水面有動靜，再等浮標沉下。",
	Week.FishPhase.BITE: "浮標沉了！按空白鍵提竿。",
	Week.FishPhase.PULLING: "魚正在拉扯，放開空白鍵。",
	Week.FishPhase.REELING: "魚回頭了，按住空白鍵收線。",
}
const MOMENT_NAMES := {
	Week.Moment.VISIT: "去休養小屋看阿嫲", Week.Moment.PLANTED: "種下第一批種子",
	Week.Moment.MARKET: "和春枝在市集見面", Week.Moment.REPAIRED: "修好北側木橋",
	Week.Moment.DELIVERED: "到 six-seven 收到便當", Week.Moment.CAUGHT: "釣到魚",
	Week.Moment.HARVESTED: "收成作物", Week.Moment.FOUGHT: "在林地打倒泥團",
}

var game := Week.new()
var stage := Stage.TITLE
var save_path := SAVE_PATH
var page: Control
var town: Town
var modal: Control
var menu_column: VBoxContainer
var menu_buttons: Array[Button] = []
var menu_status: Label
var status: Label
var date: Label
var location: Label
var objective: Label
var wallet: Label
var supplies: Label
var energy_text: Label
var health_text: Label
var energy: ProgressBar
var health: ProgressBar
var tool_buttons: Array[Button] = []
var name_input: LineEdit
var gender_input: OptionButton
var gentle_input: CheckButton
var intro_index := 0
var move_delay := 0.0
var last_move_key := KEY_NONE
var fishing_elapsed := 0.0


func _ready() -> void:
	theme = Ui.palette()
	_show_title()


func _new_page(next_stage: int, margin := 26) -> VBoxContainer:
	_close_menu()
	if is_instance_valid(page):
		remove_child(page)
		page.queue_free()
	stage = next_stage
	var layout := MarginContainer.new()
	page = layout
	add_child(layout)
	layout.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	for edge in ["top", "bottom", "left", "right"]:
		layout.add_theme_constant_override("margin_" + edge, margin)
	var body := VBoxContainer.new()
	layout.add_child(body)
	return body


func _flex(parent: Container) -> void:
	var gap := Control.new()
	if parent is VBoxContainer:
		gap.size_flags_vertical = Control.SIZE_EXPAND_FILL
	else:
		gap.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	gap.mouse_filter = Control.MOUSE_FILTER_IGNORE
	parent.add_child(gap)


func _heading(parent: Node, text: String, size_in := 36, tint := Ui.LIGHT) -> Label:
	var label := Ui.label(text, size_in, tint)
	parent.add_child(label)
	return label


func _show_title() -> void:
	var body := _new_page(Stage.TITLE, 38)
	_flex(body)
	var spread := HBoxContainer.new()
	spread.add_theme_constant_override("separation", 28)
	body.add_child(spread)
	var left := VBoxContainer.new()
	left.custom_minimum_size.x = 350
	spread.add_child(left)
	_heading(left, "春季・第一週", 18, Ui.GOLD)
	_heading(left, "新月鎮日記", 63)
	left.add_child(Ui.label("阿嫲寄來一封信。\n今年春天，沿著海線回家。", 22, Ui.SOFT))
	var settings := Ui.card(left, Ui.PANEL, Ui.LINE, 14)
	_heading(settings, "主角名字", 15, Ui.GOLD)
	name_input = LineEdit.new()
	name_input.max_length = 23
	name_input.placeholder_text = "小安"
	name_input.text_submitted.connect(func(_text: String) -> void: _begin())
	settings.add_child(name_input)
	gender_input = OptionButton.new()
	gender_input.add_item("男性主角")
	gender_input.add_item("女性主角")
	settings.add_child(gender_input)
	gentle_input = CheckButton.new()
	gentle_input.text = "輕鬆模式・林地泥團較少"
	settings.add_child(gentle_input)
	var start_button := Ui.button("開始新日記", _begin)
	start_button.add_theme_stylebox_override("normal", Ui.box(Color("#6d4d28"), Ui.EDGE, 4, 10))
	left.add_child(start_button)
	var resume := Ui.button("繼續上次的日記", _resume)
	resume.disabled = not FileAccess.file_exists(save_path)
	left.add_child(resume)
	status = Ui.label("", 15, Ui.GOLD, true)
	left.add_child(status)
	var artwork := Ui.card(spread, Ui.PANEL, Ui.EDGE, 12)
	artwork.get_parent().size_flags_horizontal = Control.SIZE_EXPAND_FILL
	artwork.get_parent().size_flags_vertical = Control.SIZE_SHRINK_CENTER
	var title_picture := Ui.art(Art.texture("scene.title_harbor.any"), Vector2(0, 289))
	artwork.add_child(title_picture)
	_heading(artwork, "新月鎮・海線", 24)
	artwork.add_child(Ui.label("種田、趕集、追著溪流回到阿嫲的窗前。", 17, Ui.SOFT))
	_flex(body)


func _begin() -> void:
	game.start(name_input.text, gender_input.selected, gentle_input.button_pressed)
	intro_index = 0
	_show_intro()


func _resume() -> void:
	if not game.load_from(save_path):
		_say("讀不到這份日記。可以開始新遊戲。")
	elif game.finished:
		_show_recap()
	else:
		_show_town("已讀取上次入睡時存下的日記。")


func _show_intro() -> void:
	var body := _new_page(Stage.INTRO, 30)
	_flex(body)
	var scene: Array = Story.INTRO[intro_index]
	var card := Ui.card(body, Ui.PANEL, Ui.EDGE, 16)
	var gender_id := "f" if game.gender == 1 else "m"
	var take := "any" if scene[3] == "letter" else gender_id
	var picture := Ui.art(Art.texture("scene.intro_%s.%s" % [scene[3], take]), Vector2(0, 340))
	card.add_child(picture)
	var bar := HBoxContainer.new()
	card.add_child(bar)
	_heading(bar, scene[0], 16, Ui.GOLD)
	_flex(bar)
	_heading(bar, "%d / %d" % [intro_index + 1, Story.INTRO.size()], 16, Ui.SOFT)
	_heading(card, scene[1], 31)
	card.add_child(Ui.label(scene[2], 20, Ui.LIGHT, true))
	var controls := HBoxContainer.new()
	card.add_child(controls)
	_flex(controls)
	if intro_index > 0:
		controls.add_child(Ui.button("上一幕", _previous_intro))
	var next_text := "抵達新月鎮  ↵" if intro_index == Story.INTRO.size() - 1 else "下一幕  ↵"
	controls.add_child(Ui.button(next_text, _next_intro))
	_flex(body)


func _previous_intro() -> void:
	intro_index -= 1
	_show_intro()


func _next_intro() -> void:
	intro_index += 1
	if intro_index < Story.INTRO.size():
		_show_intro()
	else:
		_show_town("眼前就是休養小屋。按 E 看阿嫲，或往西再往北回農舍。")


func _show_town(message: String) -> void:
	var body := _new_page(Stage.TOWN, 24)
	var header := HBoxContainer.new()
	body.add_child(header)
	var identity := VBoxContainer.new()
	identity.add_theme_constant_override("separation", 0)
	header.add_child(identity)
	_heading(identity, "新月鎮日記", 30)
	date = _heading(identity, "", 16, Ui.GOLD)
	_flex(header)
	var links := HBoxContainer.new()
	links.alignment = BoxContainer.ALIGNMENT_END
	links.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	header.add_child(links)
	links.add_child(Ui.button("日記  Tab", _diary))
	links.add_child(Ui.button("背包  B", _bag))
	var spread := HBoxContainer.new()
	spread.add_theme_constant_override("separation", 16)
	body.add_child(spread)
	town = Town.new()
	town.game = game
	spread.add_child(town)
	town.snap()
	var sidebar := Ui.card(spread, Ui.PANEL, Ui.LINE, 15)
	sidebar.get_parent().size_flags_horizontal = Control.SIZE_EXPAND_FILL
	sidebar.get_parent().custom_minimum_size.x = 260
	_heading(sidebar, game.player_name, 25)
	wallet = _heading(sidebar, "", 18, Ui.GOLD)
	energy_text = _heading(sidebar, "", 15, Ui.SOFT)
	energy = Ui.meter(100, Color("#91b975"))
	sidebar.add_child(energy)
	health_text = _heading(sidebar, "", 15, Ui.SOFT)
	health = Ui.meter(100, Color("#d87e61"))
	sidebar.add_child(health)
	supplies = Ui.label("", 15, Ui.SOFT, true)
	sidebar.add_child(supplies)
	sidebar.add_child(HSeparator.new())
	_heading(sidebar, "眼前", 15, Ui.GOLD)
	location = Ui.label("", 19, Ui.LIGHT, true)
	sidebar.add_child(location)
	_heading(sidebar, "日記待辦", 15, Ui.GOLD)
	objective = Ui.label("", 17, Ui.LIGHT, true)
	sidebar.add_child(objective)
	_flex(sidebar)
	status = Ui.label("", 17, Ui.LIGHT, true)
	status.custom_minimum_size.y = 66
	sidebar.add_child(status)
	var toolbox := HBoxContainer.new()
	toolbox.add_theme_constant_override("separation", 7)
	body.add_child(toolbox)
	tool_buttons.clear()
	for i in Week.TOOL_NAMES.size():
		var button := Ui.button("%d  %s" % [i + 1, Week.TOOL_NAMES[i]], _select_tool.bind(i))
		button.icon = Art.texture("tool." + Week.TOOL_IDS[i])
		button.add_theme_constant_override("icon_max_width", 25)
		button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		button.toggle_mode = true
		button.flat = false
		toolbox.add_child(button)
		tool_buttons.append(button)
	body.add_child(Ui.label("方向鍵／WASD 移動   E 互動   空白鍵 用工具   Q 換種子   T 等到整點   Shift 閃避", 15, Ui.SOFT))
	_say(message)
	_refresh()


func _show_recap(message := "") -> void:
	var body := _new_page(Stage.RECAP, 36)
	_flex(body)
	var notebook := Ui.card(body, Ui.PAPER, Ui.EDGE, 24)
	_heading(notebook, "第一週・寫在春天", 18, Color("#795630"))
	_heading(notebook, "%s的日記" % game.player_name, 47, Ui.INK)
	notebook.add_child(Ui.label("探望阿嫲 %d 天  ·  錢包 %d 元  ·  %s" % [
		game.visits, game.cash, "溪橋已修好" if game.has(Week.Moment.REPAIRED) else "溪橋尚待修補",
	], 18, Ui.INK))
	var moments := PackedStringArray()
	for flag in MOMENT_NAMES:
		if game.has(flag):
			moments.append(MOMENT_NAMES[flag])
	if not moments.is_empty():
		notebook.add_child(Ui.label("這週做過的事\n" + "、".join(moments), 18, Ui.INK, true))
	notebook.add_child(Ui.label("阿嫲的回憶\n" + _memory_text(), 21, Ui.INK, true))
	notebook.add_child(Ui.label("下週目標\n" + _goal_text(), 21, Ui.INK, true))
	if not message.is_empty():
		notebook.add_child(Ui.label(message, 16, Color("#79472c"), true))
	var controls := HBoxContainer.new()
	notebook.add_child(controls)
	_flex(controls)
	controls.add_child(Ui.button("返回標題", _show_title))
	_flex(body)


func _refresh() -> void:
	if stage != Stage.TOWN:
		return
	var weather := "下雨" if game.raining() else ("夜晚" if game.minute >= Week.NIGHT else "晴")
	date.text = "%s   %s   %s" % [game.date_text(), game.time_text(), weather]
	wallet.text = "錢包  %d 元" % game.cash
	energy_text.text = "體力  %d / 100" % game.stamina
	health_text.text = "健康  %d / 100" % game.health
	energy.value = game.stamina
	health.value = game.health
	supplies.text = "%s種子 ×%d　水壺 %d/12\n木材 %d　石料 %d　月露 %d" % [
		Week.CROPS[game.seed_choice], game.seeds[game.seed_choice], game.water,
		game.wood, game.stone, game.dew,
	]
	var target := game.interaction()
	if TARGET_NAMES.has(target):
		location.text = "%s  ·  E" % TARGET_NAMES[target]
	else:
		location.text = _tile_description(game.tile_at(game.front()))
	objective.text = _next_task()
	for i in tool_buttons.size():
		tool_buttons[i].set_pressed_no_signal(game.tool == i)


func _tile_description(tile: int) -> String:
	match tile:
		Week.Tile.TILLED:
			var plot: Dictionary = game.plots.get(game.front(), {})
			if plot.is_empty():
				return "整好的田地"
			var crop: int = plot.crop
			if plot.growth >= Week.CROP_NIGHTS[crop]:
				return "%s熟了  ·  空白鍵採收" % Week.CROPS[crop]
			var moisture := "濕潤" if plot.watered or game.raining() else "需要澆水"
			return "%s  %d/%d  ·  %s" % [Week.CROPS[crop], plot.growth, Week.CROP_NIGHTS[crop], moisture]
		Week.Tile.FIELD: return "田地  ·  鋤頭"
		Week.Tile.CREEK, Week.Tile.RIVER, Week.Tile.SEA: return "水邊  ·  釣竿或補水"
		Week.Tile.TREE: return "樹木  ·  斧頭"
		Week.Tile.ROCK: return "石塊  ·  十字鎬"
		Week.Tile.WEEDS: return "野草  ·  鐮刀"
		_: return "金框標出工具作用的那一格。"


func _next_task() -> String:
	if game.day == Week.LAST_DAY and game.goal == 0:
		return "按 Tab 打開日記，選一件下週想做的事。"
	if game.day >= 7 and game.memory == 0:
		return "10:00–17:00 探望阿嫲，記下一段回憶。"
	if not game.has(Week.Moment.VISIT):
		return "到診所旁的小屋看阿嫲。探望時間 10:00–17:00。"
	if not game.has(Week.Moment.PLANTED):
		return "從大路往西、再往北回農場，把小麥種在已翻好的土裡。"
	if game.day <= 5 and not game.has(Week.Moment.MARKET):
		return "週三至週五 09:00–16:00 到廣場找春枝。"
	if not game.has(Week.Moment.REPAIRED):
		return "週四起帶 8 木材與 4 石料，在北側溪橋找明珠。"
	return "可以釣魚、照料田地，或在 20:00 後到橋對岸探索。"


func _say(message: String) -> void:
	if is_instance_valid(status):
		status.text = message


func _select_tool(index: int) -> void:
	if not game.fishing.is_empty() or is_instance_valid(modal):
		_refresh()
		return
	game.tool = index
	_refresh()


func _after_action(old_day: int, message := "") -> void:
	if game.day != old_day or game.finished:
		_close_menu()
		var saved := game.save_to(save_path) == OK
		var save_error := "" if saved else "這次存檔失敗。請檢查存檔位置。"
		if game.finished:
			_show_recap(save_error)
			return
		town.snap()
		message = "新的一天開始了。"
		if game.last_income > 0:
			message += " 昨天的出貨收入 %d 元已入帳。" % game.last_income
		if game.stamina == 65:
			message = "你在農舍醒來了。今天先慢慢來。"
		if not save_error.is_empty():
			message += "\n" + save_error
	if not message.is_empty():
		_say(message)
	_refresh()


func _walk(direction: Vector2i) -> void:
	var old_day := game.day
	game.step(direction)
	_after_action(old_day)


func _use() -> void:
	var old_day := game.day
	var action := Week.TOOL_IDS[game.tool] as String
	var message := game.use_tool()
	if not game.fishing.is_empty():
		fishing_elapsed = 0.0
	town.perform(action)
	_after_action(old_day, message)


func _process(delta: float) -> void:
	if stage != Stage.TOWN:
		return
	if not game.fishing.is_empty():
		fishing_elapsed += delta
		while fishing_elapsed >= 0.1 and not game.fishing.is_empty():
			fishing_elapsed -= 0.1
			game.fish_tick(Input.is_physical_key_pressed(KEY_SPACE))
			_fishing_status()
		return
	if is_instance_valid(modal):
		return
	move_delay = maxf(0.0, move_delay - delta)
	if move_delay > 0.0:
		return
	if DIRECTIONS.has(last_move_key) and Input.is_physical_key_pressed(last_move_key):
		_walk(DIRECTIONS[last_move_key])
		move_delay = 0.135


func _fishing_status() -> void:
	var phase: int = game.fishing.phase
	if phase >= Week.FishPhase.LANDED:
		_finish_fishing()
		return
	_say("%s\n張力 %d%%  ·  收線 %d%%" % [
		FISH_HINTS[phase], game.fishing.tension, game.fishing.progress,
	])


func _finish_fishing() -> void:
	var old_day := game.day
	_after_action(old_day, game.finish_fishing())


func _unhandled_key_input(event: InputEvent) -> void:
	if not (event is InputEventKey) or not event.pressed or event.echo:
		return
	var key: int = event.physical_keycode if event.physical_keycode != KEY_NONE else event.keycode
	if stage == Stage.INTRO and key in [KEY_ENTER, KEY_SPACE, KEY_RIGHT]:
		_next_intro()
	elif stage == Stage.INTRO and key == KEY_LEFT and intro_index > 0:
		_previous_intro()
	elif stage == Stage.TOWN:
		_play_key(key)
	elif stage == Stage.TITLE and key == KEY_ENTER:
		_begin()
	else:
		return
	get_viewport().set_input_as_handled()


func _play_key(key: int) -> void:
	if not game.fishing.is_empty():
		if key == KEY_ESCAPE:
			_finish_fishing()
		elif key == KEY_SPACE:
			game.hook()
			_fishing_status()
		return
	if is_instance_valid(modal):
		if key in [KEY_ESCAPE, KEY_TAB, KEY_B]:
			_close_menu()
		elif key in range(KEY_1, KEY_1 + menu_buttons.size()):
			var button := menu_buttons[key - KEY_1]
			if not button.disabled:
				button.pressed.emit()
		return
	if DIRECTIONS.has(key):
		last_move_key = key
		move_delay = 0.17
		_walk(DIRECTIONS[key])
	elif key in range(KEY_1, KEY_9):
		_select_tool(key - KEY_1)
	else:
		match key:
			KEY_E: _interact()
			KEY_SPACE: _use()
			KEY_TAB: _diary()
			KEY_B: _bag()
			KEY_Q:
				game.seed_choice = (game.seed_choice + 1) % Week.CROPS.size()
				_select_tool(Week.Tool.PLANT)
			KEY_T:
				var old_day := game.day
				game.advance(60 - game.minute % 60)
				_after_action(old_day, "等到了下一個整點。")
			KEY_SHIFT:
				var old_day := game.day
				var message := game.dodge()
				town.perform("dodge")
				_after_action(old_day, message)
			KEY_ESCAPE: _pause_menu()


func _open_menu(title: String, description: String, portrait := "", image: Texture2D = null) -> void:
	_close_menu()
	var backdrop := ColorRect.new()
	backdrop.color = Color(0.04, 0.09, 0.1, 0.72)
	add_child(backdrop)
	backdrop.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	modal = backdrop
	var centered := CenterContainer.new()
	backdrop.add_child(centered)
	centered.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	menu_column = Ui.card(centered, Ui.PAPER, Ui.EDGE, 19)
	menu_column.get_parent().custom_minimum_size.x = 580
	var head := HBoxContainer.new()
	menu_column.add_child(head)
	if not portrait.is_empty():
		head.add_child(Ui.art(Art.texture("portrait." + portrait), Vector2(59, 59)))
	var heading := _heading(head, title, 30, Ui.INK)
	heading.size_flags_vertical = Control.SIZE_SHRINK_CENTER
	_flex(head)
	head.add_child(Ui.button("關閉  Esc", _close_menu))
	if image != null:
		menu_column.add_child(Ui.art(image, Vector2(0, 159)))
	var description_label := Ui.label(description, 17, Ui.INK, true)
	description_label.custom_minimum_size.x = 540
	menu_column.add_child(description_label)
	menu_status = Ui.label("", 15, Color("#79501e"), true)
	menu_column.add_child(menu_status)


func _option(caption: String, callback: Callable, disabled := false) -> void:
	var label := caption if menu_buttons.size() >= 9 else "%d  %s" % [menu_buttons.size() + 1, caption]
	var button := Ui.button(label, callback)
	button.alignment = HORIZONTAL_ALIGNMENT_LEFT
	button.disabled = disabled
	button.add_theme_font_size_override("font_size", 15)
	menu_column.add_child(button)
	menu_column.move_child(button, menu_column.get_child_count() - 2)
	menu_buttons.append(button)


func _close_menu() -> void:
	if is_instance_valid(modal):
		remove_child(modal)
		modal.queue_free()
	modal = null
	menu_buttons.clear()


func _interact() -> void:
	match game.interaction():
		Week.Tile.DOOR: _home()
		Week.Tile.BOX: _shipping()
		Week.Tile.NOTICE: _notice()
		Week.Tile.REST_HOUSE: _grandma()
		Week.Tile.CARPENTER: _bridge()
		Week.Tile.SEED_STALL: _seeds()
		Week.Tile.ANIMAL_STALL: _animals()
		Week.Tile.FURNITURE_STALL: _furniture()
		Week.Tile.STORE: _store()
		Week.Tile.CLINIC: _clinic()
		Week.Tile.FISHER:
			_open_menu("港邊的漁夫", "浮標沉下才提竿。魚拉扯時放開，牠回頭時再按住空白鍵。溪、河和海能釣到不同漁獲。", "fisher")
		_: _say("面向門口、人物或攤位，再按 E。")


func _home() -> void:
	var decor := PackedStringArray()
	for i in Week.FURNITURE.size():
		if game.furniture & (1 << i):
			decor.append(Week.FURNITURE[i])
	var description := "窗邊還留著阿嫲的桌子。" if decor.is_empty() else "擺在屋裡的家具：" + "、".join(decor)
	var interior := Art.texture("view.farmhouse_in").get_image()
	var symbols := ["prop.rattan_chair", "prop.tablecloth", "prop.glass_lamp"]
	var spots := [Vector2i(210, 128), Vector2i(242, 100), Vector2i(273, 99)]
	for i in symbols.size():
		if game.furniture & (1 << i):
			var prop := Art.texture(symbols[i]).get_image()
			interior.blend_rect(prop, Rect2i(Vector2i.ZERO, prop.get_size()), spots[i])
	_open_menu("農舍", description, "", ImageTexture.create_from_image(interior))
	if game.day == Week.LAST_DAY and game.goal == 0:
		_option("寫下下週目標", _diary)
	var sleep_text := "寫完這一週" if game.day == Week.LAST_DAY else "睡到隔天"
	_option(sleep_text, _sleep)


func _sleep() -> void:
	var old_day := game.day
	game.sleep()
	_after_action(old_day)


func _shipping() -> void:
	_open_menu("農舍出貨箱", "把背包裡的作物和漁獲一起出貨。收入在隔天早上入帳。\n待入帳：%d 元" % game.pending)
	_option("將作物和漁獲出貨", func() -> void:
		var income := game.ship()
		_close_menu()
		_say("出貨 %d 元，睡醒後入帳。" % income if income > 0 else "背包裡沒有可出貨的作物或漁獲。")
		_refresh())


func _notice() -> void:
	_open_menu("廣場公告欄", "市集：週三至週五 09:00–16:00\n家具攤：%s 09:00–16:00\n診所：09:00–17:00\n休養小屋：10:00–17:00\nsix-seven：07:00–23:00" % Week.DAYS[game.furniture_day - 1])


func _grandma() -> void:
	if not game.visit():
		_say("阿嫲在休息。探望時間是 10:00–17:00。")
		return
	var line := "「%s，到了就好。鑰匙有拿到嗎？先吃飯，田地慢慢來。」" % game.player_name
	if game.day >= 7:
		line = "阿嫲在窗底下挪了個位子。你想把哪一段寫進日記？"
	_open_menu("休養小屋・阿嫲", line, "grandma")
	_refresh()
	if game.day >= 7:
		for i in range(1, Story.MEMORIES.size()):
			_option(Story.MEMORIES[i], _choose_memory.bind(i))


func _choose_memory(index: int) -> void:
	game.visit(index)
	_close_menu()
	_say(Story.MEMORIES[index])
	_refresh()


func _bridge() -> void:
	if game.has(Week.Moment.REPAIRED):
		_open_menu("明珠・北木橋", "橋修好了。入夜後，請留意林地裡的泥團。", "carpenter")
		return
	_open_menu("明珠・北木橋", "週四起可以修橋。帶 8 木材和 4 石料交給明珠。修好後，就能從北側進入林地。", "carpenter")
	_option("交付材料並修橋", func() -> void:
		var old_day := game.day
		if game.repair():
			_close_menu()
			_after_action(old_day, "木橋修好了！20:00 後可以過橋探索。")
		else:
			menu_status.text = "修橋從週四開始。請確認木材與石料數量。")


func _market_is_open() -> bool:
	if game.market_open():
		return true
	_say("市集週三至週五 09:00–16:00。")
	return false


func _seeds() -> void:
	if not _market_is_open():
		return
	var first_visit := not game.has(Week.Moment.MARKET)
	game.meet_seed_vendor()
	var greeting := "春枝送你兩顆胡蘿蔔種子。每天的貨色都有點不同。" if first_visit else "春枝把今天的種子擺在桌上。"
	_open_menu("春枝・種子攤", greeting, "seed_vendor")
	_refresh()
	for slot in 2:
		var crop: int = game.seed_stock[game.day - 3][slot]
		_option("%s種子  ·  %d 元  ·  %d 個澆水的夜晚" % [
			Week.CROPS[crop], Week.CROP_PRICES[crop], Week.CROP_NIGHTS[crop],
		], _purchase.bind(game.buy_seed, slot))


func _animals() -> void:
	if not _market_is_open():
		return
	var lines := PackedStringArray(["今天可以看看這些動物。等農場蓋好屋舍後，再把牠們帶回家。"])
	for animal in game.animal_stock[game.day - 3]:
		lines.append("%s   %d 元" % [Week.ANIMALS[animal], Week.ANIMAL_PRICES[animal]])
	_open_menu("動物攤", "\n".join(lines), "animal_vendor")


func _furniture() -> void:
	if not _market_is_open():
		return
	if game.day != game.furniture_day:
		_say("家具攤的開市日貼在廣場公告欄。")
		return
	_open_menu("家具攤", "買下的家具會擺進農舍。", "furniture_vendor")
	for i in Week.FURNITURE.size():
		var owned := (game.furniture & (1 << i)) != 0
		var price := "已擺入農舍" if owned else "%d 元" % Week.FURNITURE_PRICES[i]
		_option("%s  ·  %s" % [Week.FURNITURE[i], price], _buy_furniture.bind(i), owned)


func _buy_furniture(index: int) -> void:
	if game.buy_furniture(index):
		_furniture()
		menu_status.text = "家具已送到農舍。"
		_refresh()
	else:
		menu_status.text = "目前無法購買。請確認錢包。"


func _store() -> void:
	if not game.in_hours(7, 23):
		_say("six-seven 營業時間 07:00–23:00。")
		return
	var delivery := game.meet_clerk()
	var greeting := "春枝的種子送到了。小滿送你一份照燒雞便當。" if delivery else "小滿把便當和飲料擺到櫃台。"
	_open_menu("six-seven・小滿", greeting, "clerk")
	for i in Week.FOODS.size():
		_option("%s  ·  %d 元  ·  體力 +%d" % [Week.FOODS[i], Week.FOOD_PRICES[i], Week.FOOD_ENERGY[i]],
			_purchase.bind(game.buy_food, i))


func _clinic() -> void:
	if not game.in_hours(9, 17):
		_say("診所營業時間 09:00–17:00。")
		return
	_open_menu("鎮上診所", "維他命飲補充體力，傷藥回復健康。買下後可從背包使用。", "doctor")
	for i in Week.MEDICINES.size():
		_option("%s  ·  %d 元" % [Week.MEDICINES[i], Week.MEDICINE_PRICES[i]], _purchase.bind(game.buy_medicine, i))


func _purchase(buy: Callable, item: int) -> void:
	menu_status.text = "已放進背包。" if buy.call(item) else "目前無法購買。請確認開店時間和錢包。"
	_refresh()


func _bag() -> void:
	if not game.fishing.is_empty():
		return
	var lines := PackedStringArray(["木材 %d　石料 %d　纖維 %d　月露 %d" % [
		game.wood, game.stone, game.fibre, game.dew,
	]])
	for i in Week.CROPS.size():
		lines.append("%s  ·  種子 %d  ·  收成 %d" % [Week.CROPS[i], game.seeds[i], game.crops[i]])
	var catches := PackedStringArray()
	for region in Week.FISH.size():
		for i in Week.FISH[region].size():
			if game.fish_bag[region][i] > 0:
				catches.append("%s ×%d" % [Week.FISH[region][i], game.fish_bag[region][i]])
	if not catches.is_empty():
		lines.append("漁獲  ·  " + "、".join(catches))
	_open_menu("背包", "\n".join(lines))
	var items := GridContainer.new()
	items.columns = 2
	menu_column.add_child(items)
	menu_column.move_child(items, menu_column.get_child_count() - 2)
	for i in Week.FOODS.size():
		if game.foods[i] > 0:
			_bag_item(items, "吃 %s ×%d" % [Week.FOODS[i], game.foods[i]], game.eat, i)
	for i in Week.MEDICINES.size():
		if game.medicines[i] > 0:
			_bag_item(items, "用 %s ×%d" % [Week.MEDICINES[i], game.medicines[i]], game.medicate, i)


func _bag_item(container: GridContainer, caption: String, use_item: Callable, item: int) -> void:
	var label := caption if menu_buttons.size() >= 9 else "%d  %s" % [menu_buttons.size() + 1, caption]
	var button := Ui.button(label, _consume.bind(use_item, item))
	container.add_child(button)
	menu_buttons.append(button)


func _consume(use_item: Callable, item: int) -> void:
	if use_item.call(item):
		_bag()
		menu_status.text = "已補充狀態。"
		_refresh()
	else:
		menu_status.text = "目前用不到這樣東西。"


func _memory_text() -> String:
	return "這週還沒有選擇一段回憶。" if game.memory == 0 else Story.MEMORIES[game.memory]


func _goal_text() -> String:
	return "還沒有寫下下週目標。" if game.goal == 0 else Story.GOALS[game.goal]


func _diary() -> void:
	if not game.fishing.is_empty():
		return
	var lines := PackedStringArray()
	for flag in MOMENT_NAMES:
		if game.has(flag):
			lines.append(MOMENT_NAMES[flag])
	var moments := "這一頁才剛開始。" if lines.is_empty() else "、".join(lines)
	_open_menu("第一週日記", "%s\n\n阿嫲的回憶：%s\n下週目標：%s\n\n%s" % [
		moments, _memory_text(), _goal_text(), _next_task(),
	])
	if game.day == Week.LAST_DAY:
		for i in range(1, Story.GOALS.size()):
			_option(Story.GOALS[i], _choose_goal.bind(i))


func _choose_goal(index: int) -> void:
	game.choose_goal(index)
	_close_menu()
	_say("下週的目標已寫進日記。")
	_refresh()


func _pause_menu() -> void:
	_open_menu("暫停", "日記在每天入睡或第一週結束時自動存檔。")
	_option("繼續遊戲", _close_menu)
	_option("回到標題", _show_title)
