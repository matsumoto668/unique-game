extends RefCounted

enum Tile {
	GRASS, BORDER, TILLED, FIELD, TREE, ROCK, WEEDS, CREEK, RIVER, SEA,
	PATH, BRIDGE, BROKEN, HOUSE, DOOR, BOX, NOTICE, SEED_STALL, ANIMAL_STALL,
	FURNITURE_STALL, CLINIC, REST_HOUSE, STORE, FISHER, CARPENTER,
}
enum Tool { HOE, PLANT, WATER, AXE, PICK, SICKLE, ROD, SWORD }
enum FishPhase { IDLE, WAITING, NIBBLE, BITE, PULLING, REELING, LANDED, ESCAPED }
enum Moment { VISIT = 1, PLANTED = 2, MARKET = 4, REPAIRED = 8, DELIVERED = 16,
	CAUGHT = 32, HARVESTED = 64, MEMORY = 128, FOUGHT = 256, GOAL = 512 }

const SIZE := Vector2i(26, 16)
const NIGHT := 1200
const LAST_DAY := 8
const TOOL_NAMES := ["鋤頭", "種子", "澆水壺", "斧頭", "十字鎬", "鐮刀", "釣竿", "舊劍"]
const TOOL_IDS := ["hoe", "plant", "water", "axe", "pick", "sickle", "rod", "sword"]
const DAYS := ["週一", "週二", "週三", "週四", "週五", "週六", "週日"]
const CROPS := ["小麥", "高麗菜", "胡蘿蔔", "草莓"]
const CROP_IDS := ["wheat", "cabbage", "carrot", "strawberry"]
const CROP_PRICES := [12, 25, 18, 45]
const CROP_NIGHTS := [4, 6, 4, 7]
const CROP_SALES := [28, 60, 40, 36]
const ANIMALS := ["雞", "鴨", "牛", "豬"]
const ANIMAL_PRICES := [220, 280, 680, 820]
const FOODS := [
	"照燒雞便當", "炙燒雙拼便當", "雞排咖哩便當", "椒鹽雞排便當", "醬燒雞鹹豬肉便當",
	"無糖綠茶", "冬瓜茶", "鮮奶", "罐裝咖啡",
]
const FOOD_PRICES := [38, 51, 58, 65, 73, 10, 17, 23, 24]
const FOOD_ENERGY := [35, 45, 50, 55, 60, 8, 15, 20, 10]
const MEDICINES := ["維他命飲", "傷藥"]
const MEDICINE_PRICES := [55, 48]
const FURNITURE := ["藤椅", "花布桌巾", "玻璃桌燈"]
const FURNITURE_PRICES := [45, 32, 50]
const FISH := [["溪蝦", "苦花", "銀背魚"], ["鯽魚", "鯉魚", "斑紋鱸"], ["竹筴魚", "花枝", "月紋鯛"]]
const FISH_PRICES := [[16, 22, 31], [23, 30, 38], [29, 36, 50]]
const FARM_DOOR := Vector2i(3, 3)
const NORTH_BRIDGE := Vector2i(11, 7)
const PASSABLE := [Tile.GRASS, Tile.FIELD, Tile.TILLED, Tile.PATH, Tile.BRIDGE,
	Tile.DOOR, Tile.WEEDS]
const SAVE_FORMAT := 1
const SAVE_FIELDS := [
	"player_name", "gender", "gentle", "day", "minute", "cash", "stamina", "health",
	"water", "wood", "stone", "fibre", "dew", "player", "direction", "tool", "seed_choice",
	"seeds", "crops", "fish_bag", "foods", "medicines", "pending", "last_income",
	"furniture", "furniture_day", "memory", "goal", "visits", "last_visit", "milestones",
	"seed_stock", "animal_stock", "finished", "land", "plots", "monsters",
]

var player_name: String
var gender: int
var gentle: bool
var day: int
var minute: int
var cash: int
var stamina: int
var health: int
var water: int
var wood: int
var stone: int
var fibre: int
var dew: int
var player: Vector2i
var direction: Vector2i
var tool: int
var seed_choice: int
var seeds: Array
var crops: Array
var fish_bag: Array
var foods: Array
var medicines: Array
var pending: int
var last_income: int
var furniture: int
var furniture_day: int
var memory: int
var goal: int
var visits: int
var last_visit: int
var milestones: int
var seed_stock: Array
var animal_stock: Array
var finished: bool
var land: PackedInt32Array
var plots: Dictionary
var monsters: Array[Dictionary]
var rng := RandomNumberGenerator.new()
var fishing: Dictionary


func _init() -> void:
	start()


func start(chosen_name := "", chosen_gender := 0, peaceful := false, random_seed := -1) -> void:
	player_name = chosen_name.strip_edges().left(23)
	if player_name.is_empty():
		player_name = "小安"
	gender = clampi(chosen_gender, 0, 1)
	gentle = peaceful
	if random_seed < 0:
		rng.randomize()
	else:
		rng.seed = random_seed
	day = 2
	minute = 960
	cash = 120
	stamina = 100
	health = 100
	water = 12
	wood = 0
	stone = 0
	fibre = 0
	dew = 0
	player = Vector2i(15, 9)
	direction = Vector2i.DOWN
	tool = Tool.PLANT
	seed_choice = 0
	seeds = [6, 0, 0, 0]
	crops = [0, 0, 0, 0]
	fish_bag = [[0, 0, 0], [0, 0, 0], [0, 0, 0]]
	foods = [0, 0, 0, 0, 0, 0, 0, 0, 0]
	medicines = [0, 0]
	pending = 0
	last_income = 0
	furniture = 0
	furniture_day = rng.randi_range(3, 5)
	memory = 0
	goal = 0
	visits = 0
	last_visit = 0
	milestones = 0
	seed_stock = _stock()
	animal_stock = _stock()
	finished = false
	fishing = {}
	plots = {}
	_make_map()
	_reset_monsters()


func _stock() -> Array:
	var order := [0, 1, 2, 3]
	for i in range(3, 0, -1):
		var j := rng.randi_range(0, i)
		var swap: int = order[i]
		order[i] = order[j]
		order[j] = swap
	var extra := rng.randi_range(0, 3)
	return [order.slice(0, 2), order.slice(2, 4), [extra, (extra + rng.randi_range(1, 3)) % 4]]


func _make_map() -> void:
	land.resize(SIZE.x * SIZE.y)
	for y in SIZE.y:
		for x in SIZE.x:
			var tile := Tile.GRASS
			if x == 0 or x == SIZE.x - 1 or y == 0 or y == SIZE.y - 1:
				tile = Tile.BORDER
			elif x >= 21 and y >= 13:
				tile = Tile.SEA
			elif x >= 23 and y >= 9:
				tile = Tile.RIVER
			elif y in [9, 11, 12]:
				tile = Tile.PATH
			elif x >= 12 and y == 8:
				tile = Tile.BORDER
			elif x == 11 and y < 9:
				tile = Tile.CREEK
			elif x >= 2 and x <= 9 and y >= 4 and y <= 7:
				tile = Tile.TILLED if x in range(3, 6) and y <= 5 else Tile.FIELD
			elif x in range(2, 6) and y in [1, 2]:
				tile = Tile.HOUSE
			_set_tile(Vector2i(x, y), tile)
	var placements := {
		Tile.TREE: [[7, 2], [9, 2], [9, 4], [2, 6], [8, 7], [13, 2], [16, 2],
			[19, 2], [22, 2], [24, 4], [15, 5], [18, 6], [22, 6]],
		Tile.ROCK: [[8, 4], [8, 6], [9, 6], [16, 4], [21, 5]],
		Tile.WEEDS: [[6, 4], [6, 6], [7, 5], [2, 7], [10, 5], [15, 3], [20, 6]],
		Tile.DOOR: [[3, 3]], Tile.BOX: [[5, 3]], Tile.CARPENTER: [[10, 6]],
		Tile.BROKEN: [[11, 7]], Tile.BRIDGE: [[11, 9]], Tile.NOTICE: [[3, 10]],
		Tile.SEED_STALL: [[5, 10]], Tile.ANIMAL_STALL: [[7, 10]], Tile.FURNITURE_STALL: [[9, 10]],
		Tile.CLINIC: [[13, 10]], Tile.REST_HOUSE: [[15, 10]], Tile.STORE: [[18, 10]],
		Tile.FISHER: [[22, 11]],
	}
	for tile in placements:
		for pair in placements[tile]:
			_set_tile(Vector2i(pair[0], pair[1]), tile)


func _set_tile(at: Vector2i, tile: int) -> void:
	land[at.y * SIZE.x + at.x] = tile


func tile_at(at: Vector2i) -> int:
	if Rect2i(Vector2i.ZERO, SIZE).has_point(at):
		return land[at.y * SIZE.x + at.x]
	return Tile.BORDER


func front() -> Vector2i:
	return player + direction


func interaction() -> int:
	var tile := tile_at(front())
	if player == FARM_DOOR and tile != Tile.BOX:
		return Tile.DOOR
	if tile == Tile.BROKEN:
		return Tile.CARPENTER
	return tile


func in_hours(opens: int, closes: int) -> bool:
	return minute >= opens * 60 and minute < closes * 60


func market_open() -> bool:
	return day in [3, 4, 5] and in_hours(9, 16)


func raining() -> bool:
	return day == 5


func has(moment: int) -> bool:
	return (milestones & moment) != 0


func date_text() -> String:
	return "春季第 %d 天・%s" % [day, DAYS[(day - 1) % 7]]


@warning_ignore("integer_division")
func time_text() -> String:
	return "%02d:%02d" % [(minute / 60) % 24, minute % 60]


func advance(minutes: int) -> void:
	if finished:
		return
	minute += minutes
	_monsters_act()
	if minute >= 1500 or health == 0:
		sleep(true)


func sleep(rescued := false) -> void:
	if finished:
		return
	fishing.clear()
	if day == LAST_DAY:
		finished = true
		return
	for plot in plots.values():
		if plot.watered or raining():
			plot.growth = mini(plot.growth + 1, CROP_NIGHTS[plot.crop])
		plot.watered = false
	day += 1
	minute = 360
	stamina = 65 if rescued else 100
	health = 100
	player = FARM_DOOR
	direction = Vector2i.DOWN
	last_income = pending
	cash += pending
	pending = 0
	_reset_monsters()


func step(offset: Vector2i) -> bool:
	if finished or absi(offset.x) + absi(offset.y) != 1:
		return false
	direction = offset
	var target := front()
	if tile_at(target) not in PASSABLE or (minute >= NIGHT and not _monster_at(target).is_empty()):
		return false
	player = target
	advance(4)
	return true


func dodge() -> String:
	if stamina < 3:
		return "體力不足，先休息一下。"
	var facing := direction
	var current_day := day
	if not step(-direction):
		direction = facing
		return "後方沒有能閃避的位置。"
	if day == current_day and not finished:
		stamina -= 3
		direction = facing
	return "往後閃了一步。"


func _spend(energy: int, minutes: int) -> void:
	stamina = maxi(0, stamina - energy)
	advance(minutes)


func use_tool() -> String:
	if finished:
		return "這一週已經寫進日記。"
	var at := front()
	var tile := tile_at(at)
	var water_type := [Tile.CREEK, Tile.RIVER, Tile.SEA].find(tile)
	if water_type >= 0 and tool == Tool.WATER:
		water = 12
		advance(4)
		return "澆水壺裝滿了。"
	if stamina < 4:
		return "體力不足。吃點東西，或回家睡覺。"
	if tile == Tile.TILLED and tool not in [Tool.SWORD, Tool.ROD]:
		return _tend(at)
	if tool == Tool.HOE and tile == Tile.FIELD:
		_set_tile(at, Tile.TILLED)
		_spend(3, 10)
		return "翻好了土。選種子就能播種。"
	if {Tile.TREE: Tool.AXE, Tile.ROCK: Tool.PICK, Tile.WEEDS: Tool.SICKLE}.get(tile, -1) == tool:
		return _gather(at, tile)
	if tool == Tool.ROD and water_type >= 0:
		_cast(water_type)
		return "等浮標沉下去，再按空白鍵提竿。"
	if tool == Tool.SWORD and minute >= NIGHT and _is_woods(player):
		return _swing(at)
	return "這裡用不上這件工具。朝目標轉身，再按空白鍵。"


func _tend(at: Vector2i) -> String:
	var plot: Dictionary = plots.get(at, {})
	if not plot.is_empty() and plot.growth >= CROP_NIGHTS[plot.crop]:
		crops[plot.crop] += 1
		if plot.crop == 3:
			plot.growth = 4
			plot.watered = false
		else:
			plots.erase(at)
		milestones |= Moment.HARVESTED
		advance(5)
		return "收成放進背包了。農舍旁的出貨箱可一次出貨。"
	if tool == Tool.PLANT and plot.is_empty():
		if seeds[seed_choice] == 0:
			return "這種種子用完了。按 Q 換種子。"
		seeds[seed_choice] -= 1
		plots[at] = {"crop": seed_choice, "growth": 0, "watered": false}
		milestones |= Moment.PLANTED
		_spend(1, 7)
		return "種好了。選澆水壺朝這一格澆水。"
	if tool == Tool.WATER and not plot.is_empty() and not plot.watered:
		if water == 0:
			return "水壺空了。去溪邊補水。"
		water -= 1
		plot.watered = true
		_spend(2, 7)
		return "澆過的作物會在今晚長大。"
	if plot.is_empty():
		return "這格已整好，可以播種。"
	return "這格今天已經澆過水。" if plot.watered else "作物還在長。"


func _gather(at: Vector2i, tile: int) -> String:
	var message := "纖維 +1"
	match tile:
		Tile.TREE:
			wood += 4
			message = "木材 +4"
		Tile.ROCK:
			stone += 2
			message = "石料 +2"
		Tile.WEEDS:
			fibre += 1
	_set_tile(at, Tile.FIELD if at.x <= 9 and at.y in range(4, 8) else Tile.GRASS)
	_spend(4, 12)
	return message


func repair() -> bool:
	if day < 4 or has(Moment.REPAIRED) or wood < 8 or stone < 4:
		return false
	wood -= 8
	stone -= 4
	_set_tile(NORTH_BRIDGE, Tile.BRIDGE)
	milestones |= Moment.REPAIRED
	advance(30)
	return true


func visit(choice := 0) -> bool:
	if not in_hours(10, 17):
		return false
	if last_visit != day:
		visits += 1
		last_visit = day
	milestones |= Moment.VISIT
	if day >= 7 and choice in [1, 2, 3]:
		memory = choice
		milestones |= Moment.MEMORY
	return true


func choose_goal(choice: int) -> void:
	if day == LAST_DAY and choice in [1, 2, 3]:
		goal = choice
		milestones |= Moment.GOAL


func meet_seed_vendor() -> void:
	if market_open() and not has(Moment.MARKET):
		seeds[2] += 2
		milestones |= Moment.MARKET


func meet_clerk() -> bool:
	if in_hours(7, 23) and day >= 5 and has(Moment.MARKET) and not has(Moment.DELIVERED):
		foods[0] += 1
		milestones |= Moment.DELIVERED
		return true
	return false


func _pay(price: int) -> bool:
	if cash < price:
		return false
	cash -= price
	return true


func buy_seed(slot: int) -> bool:
	if not market_open() or slot not in [0, 1]:
		return false
	var crop: int = seed_stock[day - 3][slot]
	if not _pay(CROP_PRICES[crop]):
		return false
	seeds[crop] += 1
	return true


func buy_food(item: int) -> bool:
	if not in_hours(7, 23) or item not in range(FOODS.size()) or not _pay(FOOD_PRICES[item]):
		return false
	foods[item] += 1
	return true


func buy_medicine(item: int) -> bool:
	if not in_hours(9, 17) or item not in [0, 1] or not _pay(MEDICINE_PRICES[item]):
		return false
	medicines[item] += 1
	return true


func buy_furniture(item: int) -> bool:
	if not market_open() or day != furniture_day or item not in [0, 1, 2]:
		return false
	if (furniture & (1 << item)) != 0 or not _pay(FURNITURE_PRICES[item]):
		return false
	furniture |= 1 << item
	return true


func eat(item: int) -> bool:
	if item not in range(FOODS.size()) or foods[item] == 0 or stamina == 100:
		return false
	foods[item] -= 1
	stamina = mini(100, stamina + FOOD_ENERGY[item])
	return true


func medicate(item: int) -> bool:
	if item not in [0, 1] or medicines[item] == 0:
		return false
	if item == 0 and stamina < 100:
		stamina = mini(100, stamina + 70)
	elif item == 1 and health < 100:
		health = mini(100, health + 55)
	else:
		return false
	medicines[item] -= 1
	return true


func ship() -> int:
	var income := 0
	for i in CROPS.size():
		income += crops[i] * CROP_SALES[i]
		crops[i] = 0
	for region in FISH.size():
		for i in FISH[region].size():
			income += fish_bag[region][i] * FISH_PRICES[region][i]
			fish_bag[region][i] = 0
	pending += income
	return income


func _cast(water_type: int) -> void:
	var roll := rng.randi_range(0, 99)
	fishing = {"phase": FishPhase.WAITING, "water": water_type, "target": front(),
		"ticks": rng.randi_range(8, 16), "tension": 45, "progress": 0,
		"fish": 0 if roll < 52 else (1 if roll < 85 else 2)}
	stamina -= 4


func hook() -> void:
	if fishing.phase == FishPhase.BITE:
		fishing.phase = FishPhase.REELING
		fishing.ticks = 15
	elif fishing.phase in [FishPhase.WAITING, FishPhase.NIBBLE]:
		fishing.phase = FishPhase.ESCAPED


func fish_tick(reel: bool) -> void:
	if fishing.is_empty() or fishing.phase >= FishPhase.LANDED:
		return
	fishing.ticks -= 1
	if fishing.ticks <= 0:
		match fishing.phase:
			FishPhase.WAITING:
				fishing.phase = FishPhase.NIBBLE
				fishing.ticks = 9
			FishPhase.NIBBLE:
				fishing.phase = FishPhase.BITE
				fishing.ticks = 15
			FishPhase.BITE:
				fishing.phase = FishPhase.ESCAPED
				return
			FishPhase.PULLING:
				fishing.phase = FishPhase.REELING
				fishing.ticks = 15
			FishPhase.REELING:
				fishing.phase = FishPhase.PULLING
				fishing.ticks = 9 + fishing.fish
	if fishing.phase == FishPhase.PULLING:
		fishing.tension += 8 if reel else -2
	elif fishing.phase == FishPhase.REELING:
		fishing.tension += 1 if reel else -4
		fishing.progress += 3 if reel else 0
	if fishing.tension <= 0 or fishing.tension >= 100:
		fishing.phase = FishPhase.ESCAPED
	elif fishing.progress >= 100:
		fishing.phase = FishPhase.LANDED


func finish_fishing() -> String:
	var message := "收竿了。可以再試一次。"
	if fishing.phase == FishPhase.LANDED:
		fish_bag[fishing.water][fishing.fish] += 1
		milestones |= Moment.CAUGHT
		message = "釣到%s，已放進背包。" % FISH[fishing.water][fishing.fish]
	fishing.clear()
	advance(30)
	return message


func _reset_monsters() -> void:
	monsters = [
		{"at": Vector2i(14, 7), "hp": 2, "warning": false},
		{"at": Vector2i(18, 4), "hp": 0 if gentle else 2, "warning": false},
		{"at": Vector2i(22, 5), "hp": 0 if gentle else 2, "warning": false},
	]


func _monster_at(at: Vector2i) -> Dictionary:
	for monster in monsters:
		if monster.hp > 0 and monster.at == at:
			return monster
	return {}


func _is_woods(at: Vector2i) -> bool:
	return at.x >= 12 and at.y in range(1, 8)


func _monsters_act() -> void:
	if minute < NIGHT or not _is_woods(player):
		for monster in monsters:
			monster.warning = false
		return
	for monster in monsters:
		var offset: Vector2i = player - monster.at
		var gap := absi(offset.x) + absi(offset.y)
		if monster.hp <= 0 or gap > 5:
			continue
		if gap == 1:
			if monster.warning:
				health = maxi(0, health - (8 if gentle else 18))
			monster.warning = not monster.warning
			continue
		monster.warning = false
		for step_offset in [Vector2i(signi(offset.x), 0), Vector2i(0, signi(offset.y))]:
			var next: Vector2i = monster.at + step_offset
			if _is_woods(next) and tile_at(next) in PASSABLE and _monster_at(next).is_empty():
				monster.at = next
				break


func _swing(at: Vector2i) -> String:
	var monster := _monster_at(at)
	var message := "劍揮過一陣晚風。"
	if not monster.is_empty():
		monster.hp -= 1
		message = "打中泥團了。留意牠蓄力的動作。"
		if monster.hp == 0:
			dew += 1
			milestones |= Moment.FOUGHT
			message = "泥團散開了。撿到月露 +1。"
	_spend(2, 5)
	return message


func save_to(path: String) -> Error:
	var record := {"format": SAVE_FORMAT, "rng": rng.state}
	for field in SAVE_FIELDS:
		record[field] = get(field)
	var temp := path + ".tmp"
	var file := FileAccess.open(temp, FileAccess.WRITE)
	if file == null:
		return FileAccess.get_open_error()
	file.store_var(record)
	file.flush()
	var error := file.get_error()
	file.close()
	if error != OK:
		return error
	return DirAccess.rename_absolute(temp, path)


func load_from(path: String) -> bool:
	var file := FileAccess.open(path, FileAccess.READ)
	if file == null:
		return false
	if file.get_length() < 8 or file.get_32() != file.get_length() - 4:
		return false
	file.seek(0)
	var record: Variant = file.get_var(false)
	if not (record is Dictionary) or record.get("format") != SAVE_FORMAT:
		return false
	for field in SAVE_FIELDS:
		if not record.has(field) or typeof(record[field]) != typeof(get(field)):
			return false
	if not _valid_save(record):
		return false
	for field in SAVE_FIELDS:
		if field != "monsters":
			set(field, record[field])
	monsters.assign(record.monsters)
	rng.state = record.rng
	fishing.clear()
	return true


func _valid_save(record: Dictionary) -> bool:
	if (record.day not in range(2, LAST_DAY + 1) or record.minute not in range(360, 1561)
		or record.gender not in [0, 1] or record.tool not in range(TOOL_NAMES.size())
		or record.seed_choice not in range(CROPS.size()) or record.memory not in range(4)
		or record.goal not in range(4) or record.furniture_day not in [3, 4, 5]
		or record.direction not in [Vector2i.UP, Vector2i.DOWN, Vector2i.LEFT, Vector2i.RIGHT]
		or not Rect2i(Vector2i.ZERO, SIZE).has_point(record.player)
		or record.land.size() != SIZE.x * SIZE.y or not (record.get("rng") is int)):
		return false
	for tile in record.land:
		if tile < Tile.GRASS or tile > Tile.CARPENTER:
			return false
	for field in ["seeds", "crops", "foods", "medicines"]:
		if not _valid_counts(record[field], get(field).size()):
			return false
	for field in ["fish_bag", "seed_stock", "animal_stock"]:
		if record[field].size() != 3:
			return false
		for row in record[field]:
			if not (row is Array) or not _valid_counts(row, 3 if field == "fish_bag" else 2):
				return false
			if field != "fish_bag" and (row[0] >= 4 or row[1] >= 4):
				return false
	for at in record.plots:
		var plot: Variant = record.plots[at]
		if (not (at is Vector2i) or not Rect2i(Vector2i.ZERO, SIZE).has_point(at)
			or not (plot is Dictionary) or not (plot.get("crop") in range(CROPS.size()))
			or not (plot.get("growth") in range(8)) or not (plot.get("watered") is bool)):
			return false
	if record.monsters.size() != 3:
		return false
	for monster in record.monsters:
		if (not (monster is Dictionary) or not (monster.get("at") is Vector2i)
			or not (monster.get("hp") in range(3)) or not (monster.get("warning") is bool)):
			return false
	return true


func _valid_counts(values: Array, expected: int) -> bool:
	if values.size() != expected:
		return false
	for value in values:
		if not (value is int) or value < 0:
			return false
	return true
