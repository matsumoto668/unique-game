extends RefCounted

const INK := Color("#253930")
const LIGHT := Color("#f6edcf")
const SOFT := Color("#b8c5ae")
const GOLD := Color("#efc77c")
const DARK := Color("#182b25")
const PANEL := Color("#223b31")
const LINE := Color("#405846")
const PAPER := Color("#eee4c2")
const EDGE := Color("#b59b63")


static func palette() -> Theme:
	var skin := Theme.new()
	var font := SystemFont.new()
	font.font_names = PackedStringArray(["Microsoft JhengHei", "PingFang TC", "Noto Sans CJK TC", "Noto Sans TC"])
	skin.default_font = font
	skin.default_font_size = 17
	skin.set_color("font_color", "Label", LIGHT)
	skin.set_color("font_color", "Button", LIGHT)
	skin.set_color("font_hover_color", "Button", Color("#fff2ae"))
	skin.set_color("font_pressed_color", "Button", INK)
	skin.set_color("font_disabled_color", "Button", SOFT.darkened(0.32))
	skin.set_stylebox("normal", "Button", box(DARK, LINE, 4, 8))
	skin.set_stylebox("hover", "Button", box(PANEL.lightened(0.12), EDGE, 4, 8))
	skin.set_stylebox("pressed", "Button", box(GOLD, EDGE, 4, 8))
	skin.set_stylebox("disabled", "Button", box(DARK.darkened(0.1), LINE.darkened(0.22), 4, 8))
	skin.set_color("font_color", "LineEdit", LIGHT)
	skin.set_color("caret_color", "LineEdit", GOLD)
	skin.set_stylebox("normal", "LineEdit", box(DARK, LINE, 4, 10))
	skin.set_stylebox("focus", "LineEdit", box(DARK, EDGE, 4, 10))
	skin.set_constant("separation", "VBoxContainer", 9)
	skin.set_constant("separation", "HBoxContainer", 10)
	return skin


static func box(fill: Color, edge: Color, radius := 4, inset := 12, border := 1) -> StyleBoxFlat:
	var frame := StyleBoxFlat.new()
	frame.bg_color = fill
	frame.border_color = edge
	frame.set_border_width_all(border)
	frame.set_corner_radius_all(radius)
	frame.content_margin_top = inset
	frame.content_margin_bottom = inset
	frame.content_margin_left = inset
	frame.content_margin_right = inset
	return frame


static func label(text: String, font_size := 17, tint := LIGHT, wrap := false) -> Label:
	var control := Label.new()
	control.text = text
	control.add_theme_font_size_override("font_size", font_size)
	control.add_theme_color_override("font_color", tint)
	if wrap:
		control.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	return control


static func button(text: String, callback: Callable) -> Button:
	var control := Button.new()
	control.text = text
	control.focus_mode = Control.FOCUS_NONE
	control.pressed.connect(callback)
	return control


static func card(parent: Node, fill: Color, edge: Color, margin := 14) -> VBoxContainer:
	var panel := PanelContainer.new()
	panel.add_theme_stylebox_override("panel", box(fill, edge, 5, margin))
	parent.add_child(panel)
	var column := VBoxContainer.new()
	panel.add_child(column)
	return column


static func art(texture: Texture2D, minimum: Vector2) -> TextureRect:
	var picture := TextureRect.new()
	picture.texture = texture
	picture.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	picture.custom_minimum_size = minimum
	picture.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	picture.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	picture.mouse_filter = Control.MOUSE_FILTER_IGNORE
	return picture


static func meter(value: int, color: Color) -> ProgressBar:
	var bar := ProgressBar.new()
	bar.value = value
	bar.show_percentage = false
	bar.custom_minimum_size.y = 8
	bar.add_theme_stylebox_override("background", box(DARK, LINE, 2, 0))
	bar.add_theme_stylebox_override("fill", box(color, color, 2, 0))
	return bar
