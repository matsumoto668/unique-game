extends RefCounted

const INDEX := preload("res://assets/atlas.gd").ENTRIES
static var textures := {}


static func texture(id: String) -> Texture2D:
	if not textures.has(id):
		textures[id] = load("res://assets/" + INDEX[id].path)
	return textures[id]


static func anchor(id: String) -> Vector2:
	var xy: Array = INDEX[id].anchor
	return Vector2(xy[0], xy[1])


static func frame(id: String, action: String, direction: Vector2i, elapsed: float) -> Rect2:
	var animations: Dictionary = INDEX[id].frames
	var facing := "south"
	match direction:
		Vector2i.UP: facing = "north"
		Vector2i.LEFT: facing = "west"
		Vector2i.RIGHT: facing = "east"
	var frames: Array = animations.get(action, animations.idle)[facing]
	var rate := 4.0 if action == "idle" else 13.0
	var bounds: Array = frames[int(elapsed * rate) % frames.size()]
	return Rect2(bounds[0], bounds[1], bounds[2], bounds[3])
