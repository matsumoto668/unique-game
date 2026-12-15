"""Original New Moon Diary pixel drawings. Native scale is one 32 px tile."""

import random
from PIL import Image, ImageDraw

INK = "#263642"
DARK_WOOD = "#674d47"
WOOD = "#b17d59"
LIGHT_WOOD = "#d5a16a"
GLASS = "#76b8b5"
PALE = "#f8dfae"
SIZE = 32

SEASONS = {
    "spring": ("#8bab66", "#add175", "#668d4d", "#416d52", "#ed9d9b"),
    "summer": ("#71994e", "#9dc668", "#4f814c", "#37664f", "#f6cc59"),
    "autumn": ("#b7a35e", "#dfbd72", "#aa7945", "#865b3f", "#e8894a"),
    "winter": ("#a3ab8c", "#d4d4ac", "#7e8b7a", "#597469", "#f3e6c9"),
}

ACTORS = {
    # title, hair, skin, uniform, highlight, cap/accessory
    "player_m": ("小安・男性", "#342c3b", "#d98a63", "#406b69", "#86b69c", "satchel"),
    "player_f": ("小安・女性", "#302d3a", "#de926a", "#396869", "#80b1a5", "ponytail"),
    "grandma": ("阿嫲", "#b2b6ab", "#c78667", "#9c555d", "#d78683", "bun"),
    "doctor": ("林惠真", "#493842", "#e4a17d", "#c1d0bb", "#f3e8bb", "glasses"),
    "fisher": ("蔡海生", "#62545a", "#b87e61", "#6f7953", "#b1ab68", "beanie"),
    "carpenter": ("吳明珠", "#44313d", "#dc986e", "#b37a43", "#e5b360", "pencil"),
    "seed_vendor": ("許春枝", "#847973", "#cc926b", "#934666", "#ca837c", "sunhat"),
    "clerk": ("鄭小滿", "#4c3849", "#eaae81", "#527ea0", "#99ced0", "camera"),
    "mayor": ("方清遠", "#656072", "#bd866f", "#5e5a73", "#b3a597", "tie"),
    "coworker": ("同事（未命名）", "#533947", "#ce906d", "#5d7386", "#bec4bc", "glasses"),
    "animal_vendor": ("巡迴牧場老闆（未命名）", "#685a4e", "#bb815a", "#577747", "#b1ad61", "sunhat"),
    "furniture_vendor": ("巡迴家具攤主（未命名）", "#635057", "#db9e74", "#8c6851", "#d1a671", "pencil"),
    "visitor": ("臨時旅客／傳信者（未命名）", "#68464a", "#d59073", "#926478", "#cb8e9b", "satchel"),
    "grandma_young": ("年輕時的阿嫲・回憶", "#4b313c", "#db956d", "#496e62", "#b3b680", "ponytail"),
    "fisher_father": ("海生父親・舊照片（未命名）", "#544b58", "#af7258", "#746948", "#bdb376", "beanie"),
    "grandpa": ("阿公・回憶預留（未命名）", "#857d76", "#b98160", "#816551", "#cbb182", "beanie"),
}

BUILDINGS = {
    # title, width, height, roof, wall, door x in pixels, architectural detail
    "farmhouse": ("阿嫲農舍", 128, 92, "#a4554c", "#e8c99b", 48, "porch"),
    "clinic": ("慧真診所", 96, 74, "#5b7982", "#dfdbc3", 48, "cross"),
    "rest_house": ("休養小屋", 79, 66, "#b67454", "#e6cc9d", 40, "porch"),
    "store_67": ("six-seven 便利店", 112, 76, "#3c6967", "#d8c6a3", 48, "store"),
    "villa": ("鎮長別墅", 132, 92, "#8e575c", "#f4dfb6", 64, "arches"),
    "lin_house": ("林家", 84, 71, "#666983", "#ded5a8", 40, "plants"),
    "cai_house": ("蔡家", 87, 68, "#627c7b", "#bfae8a", 40, "nets"),
    "wu_house": ("吳家", 92, 75, "#a27252", "#d4a87a", 46, "workshop"),
    "hsu_house": ("許家", 94, 71, "#934e57", "#e6c5a1", 47, "plants"),
    "cheng_house": ("鄭家", 85, 76, "#626f89", "#c6bfc1", 42, "metal"),
    "station": ("田間車站", 120, 76, "#637678", "#d8bd94", 64, "station"),
    "coop": ("小禽舍", 68, 65, "#9d654e", "#bd8a60", 32, "hatch"),
    "barn": ("小畜棚", 94, 77, "#985552", "#c58b63", 48, "hatch"),
    "glasshouse": ("玻璃棚", 95, 72, "#729f9c", "#8aaf98", 48, "glass"),
    "seed_stall": ("種子攤", 60, 50, "#ba6d64", "#c3a06e", 30, "stall"),
    "animal_stall": ("巡迴動物攤", 64, 52, "#838b53", "#b99e71", 32, "stall"),
    "furniture_stall": ("巡迴家具攤", 68, 52, "#6a8095", "#b89569", 34, "stall"),
    "harbor_shed": ("港邊棚架", 88, 66, "#608185", "#b7a48a", 44, "nets"),
    "sluice": ("舊水道水門", 100, 71, "#6d7976", "#a9a48d", 50, "sluice"),
    "city_office": ("城市辦公樓・分鏡", 96, 94, "#54677e", "#8c95a0", 48, "office"),
}

TOOLS = ("hoe", "plant", "water", "axe", "pick", "sickle", "rod", "sword")
DIRECTIONS = ("south", "west", "east", "north")
CROPS = ("wheat", "cabbage", "carrot", "strawberry")
ANIMALS = {"chicken": "雞", "duck": "鴨", "cow": "牛", "pig": "豬"}
MONSTERS = {"mudling": "田間泥團", "reedshade": "蘆影", "bubblecrab": "泡泡蟹"}


def canvas(width, height, color=None):
    return Image.new("RGBA", (width, height), color or (0, 0, 0, 0))


def tone(color, amount):
    raw = color.lstrip("#")
    rgb = (int(raw[i:i + 2], 16) for i in (0, 2, 4))
    return tuple(max(0, min(255, channel + amount)) for channel in rgb)


def oval(draw, box, color, outline=None):
    draw.ellipse(box, fill=color, outline=outline)


def tile(kind, season="spring", variation=0):
    grass, leaf, shade, deep, flower = SEASONS[season]
    colors = {
        "grass": grass, "field": "#a78d58", "soil": "#9b6852", "wet_soil": "#795248",
        "dirt": "#cbac74", "paving": "#a6a495", "sand": "#d3b787",
        "water": "#508e96", "river": "#487f90", "sea": "#396d85", "deep_water": "#385c76",
        "wood": "#b58a61", "floor": "#c4986c", "terrazzo": "#cbc9ab",
        "wall": "#879080", "border": deep, "rail": "#9b9c82", "rock_under": "#948b77",
    }
    base = colors[kind]
    image = canvas(SIZE, SIZE, base)
    draw = ImageDraw.Draw(image)
    rng = random.Random(f"{kind}/{season}/{variation}")
    for _ in range(44):
        x, y = rng.randrange(32), rng.randrange(32)
        color = tone(base, rng.choice((-16, -9, 6, 11)))
        draw.line((x, y, x + rng.randrange(1, 4), y), fill=color)
    if kind == "grass":
        for _ in range(7):
            x, y = rng.randrange(2, 30), rng.randrange(3, 30)
            draw.line((x-1, y-1, x, y, x+1, y-2), fill=rng.choice((shade, leaf)))
        if variation == 2:
            for x, y in ((5, 8), (21, 22), (23, 25), (11, 27)):
                draw.point((x, y), flower)
    elif kind in {"field", "soil", "wet_soil"}:
        for y in (6, 15, 24):
            draw.line((1, y+1, 30, y+1), fill=tone(base, -24))
            draw.line((4, y, 25, y), fill=tone(base, 18))
    elif kind in {"paving", "terrazzo", "wall"}:
        for y in (0, 15, 31):
            draw.line((0, y, 31, y), fill=tone(base, -23))
        draw.line((7, 0, 7, 14), fill=tone(base, -23))
        draw.line((23, 16, 23, 30), fill=tone(base, -23))
        if kind == "paving":
            for y in (2,17):
                draw.line((4,y,18,y),fill="#bbb5a0")
            if variation==2:
                draw.line((9,21,13,22,14,25,18,25),fill="#85877d")
    elif kind in {"water", "river", "sea", "deep_water"}:
        for _ in range(11):
            x, y = rng.randrange(27), rng.randrange(31)
            draw.line((x, y, x+rng.randrange(2, 7), y), fill=tone(base, rng.choice((24, 45, -22))))
            if y % 4 == 0:
                draw.point((x+1, y+1), tone(base, 61))
    elif kind in {"wood", "floor"}:
        for y in (7, 15, 23, 31):
            draw.line((0, y, 31, y), fill=tone(base, -43))
            draw.line((2, y-1, 29, y-1), fill=tone(base, 18))
            draw.point((rng.randrange(3, 29), y-3), DARK_WOOD)
    elif kind == "rail":
        for x in (5, 25):
            draw.rectangle((x, 0, x+2, 31), fill="#676c69")
            draw.line((x, 0, x, 31), fill="#ded4ae")
        for y in (6, 21):
            draw.rectangle((0, y, 31, y+3), fill=DARK_WOOD)
    return image


def bank_edge(direction):
    image = canvas(32,32)
    d = ImageDraw.Draw(image)
    outline = [(0,0),(31,0),(31,3),(27,3),(27,5),(22,5),(22,7),(17,7),(17,5),
               (13,5),(13,4),(8,4),(8,6),(3,6),(3,7),(0,7)]
    d.polygon(outline,fill="#7c9276")
    d.line((0,2,5,2,5,3,12,3,12,2,21,2,21,4,28,4,28,2,31,2),fill="#d8c18a",width=2)
    for x,y in ((1,8),(6,7),(11,7),(17,9),(23,7),(28,5)):
        d.line((x,y,x+2,y),fill="#aac5aa")
        d.point((x,y+2),"#a6c9ba")
    rotations={"north":0,"west":90,"south":180,"east":270}
    return image.rotate(rotations[direction])


def tree(season, kind="banyan"):
    _, leaf, shade, deep, flower = SEASONS[season]
    image = canvas(55, 65)
    draw = ImageDraw.Draw(image)
    draw.ellipse((6, 51, 48, 62), fill=(32, 48, 45, 76))
    draw.polygon(((21, 56), (25, 36), (15, 23), (21, 20), (30, 37), (39, 28),
                  (34, 45), (35, 56), (41, 60), (15, 60)), fill=DARK_WOOD, outline=INK)
    draw.line((26, 53, 27, 39), fill=LIGHT_WOOD, width=3)
    if kind == "pine":
        for y, w in ((38, 23), (28, 18), (18, 13), (13, 8)):
            draw.polygon(((27, y-13), (27-w, y+14), (27+w, y+14)), fill=deep, outline=INK)
            draw.polygon(((27, y-10), (29-w, y+11), (29, y+7)), fill=shade)
        return image
    lobes = ((4, 22, 30, 51), (25, 20, 53, 51), (5, 12, 31, 40),
             (19, 3, 44, 36), (28, 13, 52, 38), (11, 6, 33, 29))
    for left, top, right, bottom in lobes:
        oval(draw, (left, top, right, bottom), deep, tone(deep, -23))
        oval(draw, (left+2, top+1, right-3, bottom-6), shade)
        oval(draw, (left+3, top+2, right-7, bottom-12), leaf)
    rng = random.Random(f"{season}/{kind}")
    for _ in range(36):
        x, y = rng.randrange(8, 48), rng.randrange(7, 48)
        if image.getpixel((x, y))[3] == 255:
            color = rng.choice((leaf, tone(leaf, 21), deep, flower))
            draw.line((x, y, x+1, y), fill=color)
    if kind == "fruit":
        for x, y in ((18, 15), (26, 10), (37, 16), (32, 27), (13, 35), (39, 36)):
            oval(draw, (x, y, x+4, y+4), "#e3a448", "#9b5e3d")
            draw.point((x+1, y+1), "#f8d37a")
    return image


def draw_window(draw, x, y, w, h, lit):
    draw.rectangle((x-1, y-1, x+w+1, y+h+1), fill=DARK_WOOD)
    draw.rectangle((x, y, x+w, y+h), fill="#eec16b" if lit else "#5e8e8f")
    draw.line((x+1, y+1, x+w-1, y+1), fill="#fbe2a4" if lit else "#a4c7b2")
    draw.line((x+w//2, y, x+w//2, y+h), fill=DARK_WOOD)
    draw.line((x, y+h//2, x+w, y+h//2), fill=DARK_WOOD)
    draw.line((x-2, y+h+2, x+w+2, y+h+2), fill="#948169")


def building(key, state="day"):
    _, w, h, roof, wall, door, style = BUILDINGS[key]
    image = canvas(w, h)
    d = ImageDraw.Draw(image)
    lit = state == "lit"
    closed = state == "closed"
    y_roof = h*46//100
    x0, x1 = 6, w-7
    d.ellipse((1, h-12, w-2, h-1), fill=(34, 46, 39, 83))
    d.rectangle((x0, y_roof-3, x1, h-6), fill=wall, outline=INK)
    d.polygon(((x1-7, y_roof-2), (x1, y_roof-2), (x1, h-6), (x1-7, h-6)),
              fill=tone(wall, -25))
    d.rectangle((x0+1, h-12, x1-1, h-7), fill=tone(wall, -35))
    for x in range(10, w-11, 8):
        d.line((x, h-11, x, h-8), fill=tone(wall, -48))
    if style in {"stall", "station", "office", "glass", "sluice", "metal"}:
        roofshape = ((2, y_roof), (9, 8), (w-11, 8), (w-2, y_roof))
    else:
        roofshape = ((1, y_roof), (13, 8), (w-15, 8), (w-1, y_roof))
    d.polygon(roofshape, fill=roof, outline=INK)
    for y in range(12, y_roof-1, 6):
        inset = max(3, 12-(y-10)//4)
        d.line((inset, y, w-inset, y), fill=tone(roof, -37))
        for x in range(inset+3+(y%3)*2, w-inset-1, 9):
            d.line((x, y-4, x-1, y-1), fill=tone(roof, 37))
            d.point((x+1, y-2), tone(roof, 17))
    d.line((6, y_roof, w-6, y_roof), fill=tone(roof, 32), width=2)
    d.line((4, y_roof+2, w-5, y_roof+2), fill=INK, width=2)
    if style == "stall":
        for x in range(5, w-4, 8):
            d.rectangle((x, y_roof-9, min(w-5, x+7), y_roof+1),
                        fill=PALE if (x//8)%2 else tone(roof, 18))
        for x in (9, w-10):
            d.rectangle((x, y_roof+2, x+2, h-7), fill=DARK_WOOD)
        d.rectangle((13, h-20, w-14, h-9), fill=WOOD, outline=DARK_WOOD)
        for x in range(15, w-16, 9):
            d.rectangle((x, h-23, x+5, h-19), fill=roof if x%2 else PALE, outline=DARK_WOOD)
        if closed:
            d.rectangle((13, y_roof+3, w-14, h-18), fill="#888281", outline=DARK_WOOD)
            for y in range(y_roof+5, h-18, 3):
                d.line((14, y, w-15, y), fill="#aba59b")
        return image
    window_y = y_roof+11
    for x in (13, w-31):
        draw_window(d, x, window_y, 15, min(15, h-12-window_y), lit)
    door_color = "#4b7473" if style in {"porch", "plants", "glass", "store"} else "#87604c"
    d.rectangle((door-9, h-33, door+9, h-7), fill=INK)
    d.rectangle((door-7, h-31, door+7, h-7), fill=door_color)
    d.rectangle((door-5, h-28, door+4, h-19), outline=tone(door_color, 45))
    d.point((door+4, h-14), "#f8cf77")
    d.rectangle((door-12, h-8, door+12, h-4), fill="#938271")
    d.line((door-12, h-8, door+12, h-8), fill=PALE)
    if style == "porch":
        d.rectangle((7, y_roof+4, w-8, y_roof+7), fill=WOOD)
        for x in (8, w-12):
            d.rectangle((x, y_roof+7, x+3, h-8), fill=DARK_WOOD)
            d.line((x, y_roof+8, x, h-9), fill=LIGHT_WOOD)
    if style in {"cross", "store", "station"}:
        plate = "#487d79" if style == "store" else PALE
        d.rectangle((door-14, y_roof+5, door+14, y_roof+13), fill=plate, outline=DARK_WOOD)
        if style == "cross":
            d.line((door-3, y_roof+9, door+3, y_roof+9), fill="#af504e", width=3)
            d.line((door, y_roof+6, door, y_roof+12), fill="#af504e", width=3)
        elif style == "store":
            d.text((door-6, y_roof+3), "67", fill=PALE)
            d.line((11, h-16, w-12, h-16), fill="#bfa66a")
        else:
            d.line((door-8, y_roof+10, door+8, y_roof+10), fill="#52726c")
    if style in {"nets", "workshop", "hatch", "sluice"}:
        d.rectangle((door-10, h-31, door+10, h-8), fill=DARK_WOOD, outline=INK)
        for x in range(door-8, door+11, 4):
            d.line((x, h-27, x, h-9), fill=WOOD)
        if style == "nets":
            d.polygon(((12, h-29), (27, h-27), (22, h-16)), fill="#b8ad7b", outline="#706950")
            d.line((15, h-27, 23, h-20), fill=DARK_WOOD)
        if style == "sluice":
            d.rectangle((door-12, h-23, door+12, h-7), fill="#568c94")
            for x in range(door-10, door+13, 5):
                d.line((x, h-22, x, h-10), fill="#a0cdba")
    if style in {"glass", "office"}:
        for x in range(12, w-8, 13):
            d.line((x, 12, x, y_roof-2), fill="#c7d7ae")
            if style == "office":
                draw_window(d, x-4, h-46, 8, 10, lit)
    if style == "arches":
        for x in (19, door, w-21):
            d.ellipse((x-11, h-38, x+11, h-17), fill="#a58b80")
            d.rectangle((x-11, h-28, x+11, h-8), fill="#a58b80")
            d.ellipse((x-8, h-35, x+8, h-17), fill="#615f65")
            d.rectangle((x-8, h-26, x+8, h-8), fill="#615f65")
            d.line((x-13, h-9, x+13, h-9), fill=PALE)
    if style == "station":
        d.rectangle((7,h-16,w-8,h-11),fill="#a87859",outline=DARK_WOOD)
        d.line((9,h-16,w-9,h-16),fill=PALE)
        for x in (11,w-14):
            d.rectangle((x,y_roof+4,x+4,h-10),fill=DARK_WOOD)
    if style == "metal":
        for x in range(8,w-8,7):
            d.line((x,y_roof+6,x,h-11),fill=tone(wall,-19))
        d.rectangle((w-18,y_roof-15,w-11,y_roof-6),fill="#b2b3a1",outline=INK)
    if style == "workshop":
        d.rectangle((9,h-18,23,h-10),fill=WOOD,outline=DARK_WOOD)
        d.line((11,h-17,19,h-17),fill=PALE)
    if style in {"plants", "porch", "arches"}:
        for x in (16, w-19):
            d.rectangle((x-2, h-14, x+4, h-8), fill="#aa674f", outline=DARK_WOOD)
            oval(d, (x-4, h-20, x+5, h-13), "#719557", "#55734f")
            d.point((x+1, h-17), "#d1b676")
    if closed and style not in {"hatch", "sluice"}:
        d.rectangle((door-8, h-32, door+8, h-8), fill="#8a827a", outline=DARK_WOOD)
        for y in range(h-29, h-8, 4):
            d.line((door-7, y, door+7, y), fill="#c1ae96")
    return image


def person(key, facing="south", action="idle", frame=0):
    _, hair, skin, top, high, accessory = ACTORS[key]
    image = canvas(40, 48)
    d = ImageDraw.Draw(image)
    side = -1 if facing == "west" else 1
    swing = (0, 2, 0, -2)[frame % 4] if action == "walk" else 0
    offset = -1 if (action == "walk" and frame % 2) or (action == "idle" and frame % 2) else 0
    if action in {"sit", "sleep"}:
        offset = 3+frame%2
    if action == "dodge":
        offset = (0, 3, 4, 0)[frame % 4]
    cx, hy = 20, 9+offset
    d.ellipse((9, 39, 31, 44), fill=(31, 39, 31, 82))
    for x, step in ((15, -swing), (23, swing)):
        d.rectangle((x-2, 32+offset, x+2, min(41, 39+step)), fill="#444756", outline=INK)
        d.rectangle((x-3, min(41, 39+step), x+3, min(43, 41+step)), fill="#685249", outline=INK)
    d.polygon(((13, 24+offset), (26, 24+offset), (29, 34+offset), (11, 34+offset)),
              fill=top, outline=INK)
    d.line((15, 26+offset, 15, 33+offset), fill=high, width=2)
    if facing != "north":
        d.line((20, 28+offset, 20, 34+offset), fill=tone(top, -32))
    for x, delta in ((12, swing if facing in ("east", "west") else -swing), (27, -swing)):
        d.line((x, 27+offset, x+(1 if x>20 else -1), 34+offset+delta), fill=INK, width=5)
        d.line((x, 27+offset, x+(1 if x>20 else -1), 33+offset+delta), fill=top, width=3)
        d.point((x+(1 if x>20 else -1), 34+offset+delta), skin)
    if accessory in {"bun", "ponytail"}:
        oval(d, (8, hy+4, 15, hy+15), hair, INK)
    oval(d, (10, hy-4, 29, hy+14), hair, INK)
    oval(d, (12, hy-4, 26, hy+4), tone(hair, 36))
    if facing == "south":
        oval(d, (12, hy+1, 27, hy+14), skin, INK)
        d.polygon(((11, hy+5), (13, hy-2), (26, hy-2), (28, hy+5), (22, hy+2), (16, hy+5)), fill=hair)
        eyes = (16, 23)
    elif facing == "north":
        d.line((16, hy+4, 15, hy+10), fill=tone(hair, 25), width=2)
        eyes = ()
    else:
        x = cx+side*3
        oval(d, (x-5, hy+1, x+6, hy+14), skin, INK)
        d.line((cx-side*6, hy+3, cx-side*5, hy+10), fill=hair, width=3)
        eyes = (cx+side*5,)
    for x in eyes:
        d.line((x, hy+7, x, hy+8), fill=INK)
        d.point((x-side, hy+10), tone(skin, -21))
    if eyes:
        d.line((cx+(side if len(eyes) == 1 else -1), hy+12, cx+2, hy+12), fill=tone(skin, -35))
    if accessory == "beanie":
        oval(d, (10, hy-5, 29, hy+4), "#4b5874", INK)
        d.line((12, hy+1, 27, hy+1), fill="#8590a6", width=2)
    if accessory == "sunhat":
        d.rectangle((11, hy-2, 28, hy+3), fill="#dfb675", outline=DARK_WOOD)
        d.line((7, hy+3, 32, hy+3), fill="#f1cf8d", width=2)
    if accessory == "pencil":
        d.line((25, hy, 28, hy+5), fill="#edbd63", width=2)
    if accessory == "glasses" and eyes:
        for x in eyes:
            d.rectangle((x-2, hy+6, x+2, hy+9), outline="#644955")
    if accessory == "tie" and facing != "north":
        d.line((20, 25+offset, 20, 30+offset), fill="#b66e60", width=2)
    if accessory in {"satchel", "ponytail", "camera"}:
        d.line((15, 24+offset, 26, 33+offset), fill="#d4a275", width=2)
        d.rounded_rectangle((23, 30+offset, 30, 37+offset), 2,
                            fill="#ad6d50" if accessory != "camera" else "#344955", outline=INK)
    if accessory == "bun" and facing != "north":
        d.line((13, 25+offset, 26, 25+offset), fill="#edc491")
        d.point((19, 30+offset), PALE)
    if action in TOOLS or action in {"harvest", "repair", "mend_net", "stock", "photo",
                                      "hand_key", "serve", "tea", "read", "shop", "travel", "write"}:
        held = {"harvest": "cabbage", "repair": "axe", "mend_net": "net", "stock": "crate",
                "photo": "camera", "hand_key": "key", "serve": "medicine", "tea": "tea",
                "read": "letter", "shop": "crate", "travel": "parcel", "write": "diary"}.get(action, action)
        reach = (1, 4, 7, 2)[frame % 4]
        end_x = min(33, max(6, cx+side*(6+reach//2)))
        y = 29+offset-reach
        d.line((cx+side*6, 26+offset, end_x, y+4), fill=skin, width=3)
        image.alpha_composite(icon(held).resize((15, 15), Image.Resampling.NEAREST),
                              (max(0, min(25, end_x-7)), max(0, y-8)))
        if action == "water" and frame == 2:
            for dx, dy in ((1, 2), (4, 4), (6, 8), (3, 8)):
                d.point((end_x+dx*side, y+dy), "#a1d4d6")
    if action == "sword" and frame == 2:
        d.arc((3, 15, 36, 42), 10 if side == 1 else 95, 84 if side == 1 else 162, fill=PALE, width=2)
    if action == "sleep":
        image = image.rotate(90, Image.Resampling.NEAREST, center=(20, 34))
        image = image.transform(image.size, Image.Transform.AFFINE, (1, 0, 0, 0, 1, -9))
    return image


def portrait(key):
    name, hair, skin, top, high, accessory = ACTORS[key]
    image = canvas(80, 80)
    d = ImageDraw.Draw(image)
    d.polygon(((5, 79), (9, 63), (21, 56), (55, 55), (70, 64), (77, 79)), fill=top, outline=INK)
    d.line((18, 65, 12, 78), fill=high, width=2)
    if accessory in {"bun", "ponytail"}:
        oval(d, (7, 24, 32, 57), hair, INK)
        d.arc((11, 28, 29, 48), 92, 246, fill=tone(hair, 45), width=2)
    oval(d, (17, 7, 64, 57), hair, INK)
    d.rectangle((31, 47, 48, 61), fill=skin, outline=INK)
    oval(d, (22, 16, 61, 55), skin, INK)
    oval(d, (23, 24, 29, 39), tone(skin, 10))
    d.arc((29, 22, 64, 56), 10, 103, fill=tone(skin, -35), width=3)
    fringe = ((19, 29), (19, 17), (26, 10), (50, 9), (60, 16), (62, 26),
              (55, 23), (48, 17), (44, 20), (32, 25), (27, 30))
    d.polygon(fringe, fill=hair, outline=INK)
    d.line((24, 17, 34, 13, 42, 13), fill=tone(hair, 44), width=2)
    for x in (33, 51):
        d.line((x-3, 29, x+3, 28), fill=tone(hair, 15))
        if key in {"grandma", "fisher", "grandpa", "fisher_father"}:
            d.arc((x-3, 31, x+3, 37), 198, 342, fill=INK, width=2)
            d.line((x-3, 39, x-1, 40), fill=tone(skin, -33))
        else:
            oval(d, (x-2, 32, x+2, 37), INK)
            d.point((x-1, 33), PALE)
        d.line((x-3, 41, x+1, 41), fill=tone(skin, -21))
    d.line((42, 36, 41, 41, 44, 40), fill=tone(skin, -15))
    d.line((38, 45, 41, 47, 46, 45), fill="#89514e", width=2)
    if accessory == "glasses":
        for x in (33, 51):
            d.rounded_rectangle((x-6, 29, x+6, 40), 3, outline="#624a56", width=2)
        d.line((39, 33, 45, 33), fill=INK)
    if accessory in {"beanie", "sunhat"}:
        cap = "#536584" if accessory == "beanie" else "#dab87c"
        oval(d, (17, 3, 63, 22), cap, INK)
        d.rounded_rectangle((13, 14, 66, 25), 4, fill=cap, outline=INK)
        d.line((18, 16, 59, 16), fill=tone(cap, 31), width=2)
    if accessory == "pencil":
        d.line((23, 23, 18, 35), fill="#e1b16a", width=3)
    if accessory == "tie":
        d.polygon(((38, 59), (46, 59), (47, 73), (43, 78), (39, 73)), fill="#c57e6d")
    if accessory in {"satchel", "ponytail", "camera"}:
        d.line((24, 59, 64, 79), fill="#c29373", width=4)
    if accessory == "bun":
        for x, y in ((25, 67), (33, 74), (53, 64), (60, 74)):
            d.line((x-2, y, x+2, y), fill="#eab99d")
            d.line((x, y-2, x, y+2), fill="#eab99d")
    return image


def creature(key, facing, action, frame):
    image = canvas(40, 48)
    d = ImageDraw.Draw(image)
    d.ellipse((6, 35, 34, 43), fill=(29, 46, 41, 82))
    direction = -1 if facing == "west" else 1
    lift = (0, 3, 4, 1)[frame % 4] if action in {"attack", "walk", "swim"} else frame % 2
    cy = 32-lift
    if action == "sleep":
        cy += 3
    if key in {"chicken", "duck"}:
        cream = "#f5ebcd" if key == "chicken" else "#c7d1a7"
        oval(d, (10, cy-10, 30, cy+6), cream, INK)
        oval(d, (13, cy-7, 24, cy+2), tone(cream, -35))
        hx = 20+direction*8
        hy = cy-8+(5 if action == "eat" and frame % 2 else 0)
        oval(d, (hx-5, hy-5, hx+5, hy+4), cream, INK)
        d.polygon(((hx+direction*4, hy), (hx+direction*8, hy+1), (hx+direction*4, hy+3)), fill="#e1a554", outline=DARK_WOOD)
        if key == "chicken":
            d.rectangle((hx-2, hy-6, hx+1, hy-4), fill="#c96755")
        d.point((hx+direction*2, hy-1), INK)
        if action != "swim":
            for x in (16, 23):
                d.line((x, cy+4, x+1, cy+8+(frame % 2)), fill="#bc8b45", width=2)
    elif key in {"cow", "pig"}:
        body = "#e9dcc2" if key == "cow" else "#da9c95"
        oval(d, (7, cy-19, 31, cy+3), body, INK)
        for x in (10, 25):
            d.rectangle((x, cy-3, x+4, cy+7+(frame % 2)), fill=tone(body, -38), outline=INK)
        hx = 20+direction*10
        oval(d, (hx-6, cy-17, hx+6, cy-5), body, INK)
        oval(d, (hx-4, cy-10, hx+5, cy-5), "#b87c77", INK)
        d.point((hx+2, cy-8), INK)
        d.point((hx, cy-14), INK)
        if key == "cow":
            oval(d, (10, cy-16, 18, cy-5), "#65545a")
            oval(d, (20, cy-17, 26, cy-11), "#705859")
            d.line((hx-3, cy-18, hx-5, cy-22), fill="#e3c08e", width=2)
        else:
            d.arc((17-direction*11, cy-20, 23-direction*11, cy-13), 0, 300, fill="#a96168", width=2)
    else:
        color = {"mudling": "#a37b6b", "reedshade": "#7a9471", "bubblecrab": "#bd7962"}[key]
        if action == "vanish":
            for x, y in ((10, 32), (17, 24), (23, 28), (28, 35)):
                radius = max(1, 4-frame)
                oval(d, (x, y, x+radius, y+radius), tone(color, 31))
            return image
        if action == "hurt":
            color = "#d9a487"
        spread = 3 if action == "warning" and frame % 2 else 0
        oval(d, (8-spread, cy-13+spread, 32+spread, cy+5), color, INK)
        oval(d, (13-spread, cy-12+spread, 29, cy), tone(color, 28))
        for x in (15, 24):
            d.line((x, cy-4, x, cy-2), fill=INK, width=2)
        if key == "reedshade":
            for x, dx in ((13, -5), (19, 0), (25, 7)):
                d.line((x, cy-10, x+dx, cy-25), fill="#58775d", width=2)
                d.point((x+dx, cy-25), "#d5bf79")
        if key == "bubblecrab":
            for x in (6, 32):
                oval(d, (x-3, cy-5, x+3, cy+4), "#d79370", INK)
            oval(d, (31, cy-18, 35, cy-14), None, "#b8d0bc")
        if action == "warning":
            d.line((20, 7, 20, 11), fill="#ffce71", width=2)
            d.point((20, 13), PALE)
    if facing == "north":
        replacement = "#b99981" if key in MONSTERS else "#dbbf96"
        d.line((18, cy-10, 22, cy-10), fill=replacement, width=2)
    return image


def crop(key, phase):
    image = canvas(32, 32)
    d = ImageDraw.Draw(image)
    growth = ("seed", "sprout", "growing", "ripe", "regrow").index(phase)
    for cx, cy in ((8, 21), (17, 23), (25, 19)):
        if growth == 0:
            d.point((cx, cy), "#e4bc75")
            continue
        height = (0, 6, 11, 15, 9)[growth]
        d.line((cx, cy+1, cx, cy-height), fill="#527647", width=2)
        for direction in (-1, 1):
            d.line((cx, cy-1, cx+direction*4, cy-height+3), fill="#83a451", width=2)
        if key == "wheat" and growth >= 2:
            for off in (0, 3, 6):
                oval(d, (cx-2, cy-height+off, cx+2, cy-height+off+3),
                     "#e2bd65" if growth == 3 else "#b3af60", "#8d8147")
        elif key != "wheat" and growth >= 2:
            oval(d, (cx-5, cy-10, cx+4, cy-3), "#537750", "#395948")
            oval(d, (cx-4, cy-11, cx+3, cy-5), "#9aba6b", "#789954")
            if growth == 3:
                if key == "cabbage":
                    oval(d, (cx-4, cy-12, cx+4, cy-4), "#b5c77d", "#557447")
                    d.arc((cx-3, cy-11, cx+2, cy-6), 35, 190, fill="#e2dca1")
                elif key == "carrot":
                    d.polygon(((cx-2, cy-4), (cx+3, cy-4), (cx, cy+1)), fill="#e99555")
                else:
                    for x in (cx-3, cx+2):
                        oval(d, (x-1, cy-6, x+2, cy-2), "#c75f58", "#963f4f")
                        d.point((x, cy-4), PALE)
    return image


def icon(key):
    image = canvas(32, 32)
    d = ImageDraw.Draw(image)
    if key in TOOLS:
        if key in {"water", "plant"}:
            if key == "water":
                oval(d, (7, 13, 23, 24), "#699891", INK)
                d.arc((7, 6, 17, 19), 150, 350, fill=INK, width=2)
                d.polygon(((20, 17),(29, 11),(29, 15),(23, 22)), fill="#78afa4", outline=INK)
                d.line((11, 15, 20, 15), fill="#c8d0ad", width=2)
            else:
                d.polygon(((10, 7),(23, 7),(25, 24),(7, 24)), fill=LIGHT_WOOD, outline=INK)
                d.rectangle((11, 12, 21, 19), fill=PALE)
                d.line((14, 17, 19, 14), fill="#80925a", width=2)
            return image
        if key == "sword":
            d.line((8, 24, 22, 9), fill=DARK_WOOD, width=5)
            d.polygon(((14, 17), (23, 7), (26, 6), (25, 10), (17, 20)), fill="#c8d3c8", outline=INK)
            d.line((12, 15, 19, 21), fill="#d7aa66", width=3)
            return image
        d.line((7, 24, 23, 8), fill=INK, width=5)
        d.line((7, 23, 22, 8), fill=LIGHT_WOOD, width=2)
        if key == "rod":
            d.line((23, 7, 28, 13, 28, 21), fill="#a7ae92")
            d.point((28, 22), "#de8c69")
        else:
            outlines = {"hoe": ((17, 7),(21, 3),(28, 10),(26, 14)),
                        "axe": ((17, 5),(26, 4),(29, 10),(24, 16)),
                        "pick": ((16, 7),(23, 3),(28, 6),(30, 11),(24, 8)),
                        "sickle": ((21, 10),(29, 3),(30, 7),(26, 14),(20, 15))}
            d.polygon(outlines[key], fill="#abbcaf", outline=INK)
        return image
    if key in CROPS:
        return crop(key, "ripe")
    if key == "rock":
        d.polygon(((4, 23),(6, 16),(13, 11),(23, 13),(28, 19),(26, 25),(11, 27)),
                  fill="#818985", outline="#455e62")
        d.polygon(((7, 18),(14, 12),(24, 15),(20, 18),(12, 20)), fill="#b1b3a0")
        return image
    if key in {"weed", "reeds", "shrub", "flowers"}:
        for x, y, lean in ((8, 12, -3), (13, 14, -2), (19, 10, 2), (23, 16, 3)):
            d.line((15, 28, x, y), fill="#496e54", width=2)
            d.line((x, y+6, x+lean, y+1), fill="#81a454", width=2)
            if key == "flowers":
                oval(d, (x-2, y-2, x+2, y+2), "#edc599", "#c99184")
        return image
    if key in {"damaged_bridge", "bridge", "boardwalk", "fence", "rail_fence", "breakwater"}:
        if key == "breakwater":
            for x, y in ((0, 17),(10, 10),(19, 18)):
                d.polygon(((x, y+7),(x+4, y),(x+10, y+2),(x+12, y+9),(x+3, y+13)),
                          fill="#8d8e86", outline="#546a71")
            return image
        if key in {"fence", "rail_fence"}:
            d.line((0, 16, 31, 16), fill=DARK_WOOD, width=4)
            d.line((0, 15, 31, 15), fill=LIGHT_WOOD, width=2)
            for x in (3, 27):
                d.rectangle((x, 10, x+3, 25), fill=WOOD, outline=DARK_WOOD)
            return image
        for x in range(0, 32, 4):
            if key != "damaged_bridge" or x in {0, 4, 24, 28}:
                d.rectangle((x, 8+(x%3), x+3, 24-(x%3)), fill=LIGHT_WOOD, outline=DARK_WOOD)
                d.line((x+1, 11, x+1, 20), fill="#e1b47e")
        if key != "damaged_bridge":
            for y in (7, 23):
                d.line((0, y, 31, y), fill=DARK_WOOD, width=2)
                d.line((0, y-1, 31, y-1), fill=WOOD)
        else:
            d.line((4, 9, 14, 19), fill="#987755", width=2)
        return image
    if key in {"bed", "exam_bed"}:
        d.rectangle((4, 4, 27, 28), fill=DARK_WOOD, outline=INK)
        d.rectangle((6, 6, 25, 11), fill="#e6d1ac", outline="#9e9181")
        d.rectangle((6, 12, 25, 25), fill="#778e8d" if key == "bed" else "#a9b9ac")
        for x in (9, 15, 21):
            d.line((x, 13, x, 24), fill="#acc1ab")
        return image
    if key in {"crate", "shipping_box", "wardrobe", "stove", "shelf", "counter", "table", "trough", "bench", "chair",
               "chest", "sign", "mailbox", "machine", "mat", "planter", "rain_barrel", "pump", "display_case", "workbench"}:
        color = {"mat": "#997b7e", "mailbox": "#ad665d", "stove": "#85938a", "pump": "#62958a",
                 "machine": "#648687", "display_case": "#769c97", "planter": "#7d8957"}.get(key, WOOD)
        high = tone(color, 33)
        x0, y0, x1, y1 = (4, 13, 27, 27)
        if key in {"wardrobe", "shelf", "sign"}:
            y0 = 5
        elif key in {"chair", "mailbox", "rain_barrel", "pump", "machine"}:
            x0, x1 = 8, 23
        elif key in {"mat", "trough", "bench"}:
            y0, y1 = 19, 27
        d.rectangle((x0, y0, x1, y1), fill=color, outline=INK)
        d.polygon(((x0, y0),(x0+4, y0-4),(x1-3, y0-4),(x1, y0)), fill=high, outline=INK)
        for y in range(y0+4, y1, 5):
            d.line((x0+1, y, x1-1, y), fill=tone(color, -31))
        if key in {"crate", "shipping_box", "chest"}:
            d.line((x0+1, y1-1, x1-1, y0+2), fill=high, width=2)
        if key in {"table", "bench", "chair", "workbench"}:
            for x in (x0+1, x1-2):
                d.line((x, y1-2, x, min(31,y1+3)), fill=DARK_WOOD, width=2)
        if key == "sign":
            d.rectangle((x0+3, y0+3, x1-3, y1-7), fill=PALE)
            d.line((10, 13, 21, 13), fill="#857963")
        return image
    if key in {"lamp", "lantern", "streetlamp", "lantern_off"}:
        d.line((16, 29, 16, 8), fill="#5c5353", width=3)
        d.line((16, 10, 22, 10), fill=INK, width=2)
        d.polygon(((18, 11),(25, 11),(27, 16),(16, 16)), fill=DARK_WOOD, outline=INK)
        d.rectangle((19, 17, 24, 21), fill=PALE if key != "lantern_off" else "#9b9585")
        return image
    if key in {"boat", "rescue_car", "train", "bicycle"}:
        color = {"boat": "#688b9c", "rescue_car": "#ac8e73", "train": "#c9c3a6", "bicycle": "#a16d62"}[key]
        if key == "boat":
            d.polygon(((1, 24),(8, 13),(26, 13),(31, 20),(23, 27),(7, 27)), fill=color, outline=INK)
            d.rectangle((9, 15, 22, 22), fill=WOOD, outline=INK)
            d.line((13, 10, 20, 24), fill=PALE)
        else:
            for x in (5, 22):
                oval(d, (x, 23, x+7, 30), "#4d535b", INK)
            d.polygon(((2, 24),(3, 18),(9, 13),(22, 13),(28, 17),(31, 24)), fill=color, outline=INK)
            d.rectangle((11, 15, 21, 18), fill="#73989b")
        return image
    if key == "foam" or key == "sparkle" or key == "splash" or key == "rain":
        for x, y in ((4, 20),(9, 7),(14, 24),(23, 11),(26, 25)):
            d.line((x, y, x+(2 if key == "rain" else 4), y+(-5 if key == "rain" else 1)),
                   fill="#c3d9c1" if key != "sparkle" else "#ffdfa0")
        return image
    if key in {"egg", "duck_egg", "milk", "truffle"}:
        color = {"egg": "#eee0bd", "duck_egg": "#c8d5af", "milk": "#eddbad", "truffle": "#836551"}[key]
        oval(d, (10, 8, 22, 25), color, DARK_WOOD)
        if key == "milk":
            d.rectangle((13, 6, 19, 10), fill="#88a6a0", outline=INK)
        return image
    if key.startswith("fish_") or key in {"shrimp", "shell", "crab"}:
        color = ["#7bac97", "#9c98b1", "#7ea8b1", "#c99a74", "#dfaa8d"][sum(map(ord,key))%5]
        if key == "shell":
            oval(d, (7, 9, 25, 24), color, INK)
            for x in (8, 12, 16, 20, 24):
                d.line((16, 24, x, 11), fill=PALE)
        elif key == "crab":
            oval(d, (8, 13, 24, 24), color, INK)
            oval(d, (2, 12, 9, 18), color, INK)
            oval(d, (23, 12, 30, 18), color, INK)
        else:
            d.polygon(((4, 17),(10, 12),(21, 12),(25, 16),(29, 11),(29, 22),(25, 18),
                       (18, 22),(10, 22)), fill=color, outline=INK)
            d.line((11, 14, 21, 15), fill=PALE)
            d.point((8, 16), INK)
        return image
    if key in {"letter", "diary", "photo", "map_scroll", "parcel", "seed_bag", "photo_book", "newspaper"}:
        color = "#9f6458" if key in {"diary", "photo_book"} else PALE
        d.rectangle((5, 7, 26, 25), fill=color, outline=DARK_WOOD)
        if key == "letter":
            d.line((6, 8, 15, 17, 25, 8), fill=WOOD)
            d.rectangle((14, 15, 17, 18), fill="#b96e60")
        else:
            d.rectangle((8, 10, 23, 22), fill="#a3af85", outline=DARK_WOOD)
            d.line((10, 19, 14, 15, 19, 18, 22, 13), fill="#f1d7a0")
        return image
    if key == "key":
        oval(d, (6, 8, 16, 18), "#cfab64", DARK_WOOD)
        oval(d, (9, 11, 13, 15), (0,0,0,0), DARK_WOOD)
        d.line((14, 16, 24, 24, 27, 21), fill="#cfab64", width=3)
        return image
    if key in {"medicine", "tonic", "tea", "juice", "coffee", "water_bottle", "dew", "sea_glass", "sun_glass"}:
        color = {"medicine":"#b76d77", "tonic":"#75a08b", "tea":"#b9ae76", "juice":"#d4a569", "coffee":"#987571",
                 "dew":"#a9bbd6", "sea_glass":"#6d9f93", "sun_glass":"#f0b76d"}.get(key, GLASS)
        d.rounded_rectangle((10, 10, 22, 26), 4, fill=color, outline=INK)
        d.rectangle((12, 6, 19, 11), fill=PALE, outline=DARK_WOOD)
        d.line((12, 15, 12, 21), fill=tone(color, 58))
        return image
    if key in {"net", "camera", "stamp", "film", "bollard", "ropes", "stone_weight", "rail_sign"}:
        d.rounded_rectangle((7, 10, 25, 25), 4, fill="#6f887e", outline=INK)
        oval(d, (12, 13, 21, 22), "#9bc5b0", "#47656e")
        if key == "net":
            for x in (10, 15, 20):
                d.line((x, 12, x+3, 24), fill=PALE)
        return image
    # Original ingredient / stock pictures use a distinct color and silhouette per item.
    rng = random.Random(key)
    color = rng.choice(("#a77c53", "#b36556", "#92a16d", "#bd9265", "#a78491", "#759d90"))
    if key.startswith("bento") or key in {"soup", "egg_roll", "strawberry_milk", "fish_dish", "festival_food"}:
        d.rounded_rectangle((3, 9, 29, 24), 4, fill="#836d5c", outline=INK)
        d.rectangle((6, 12, 15, 21), fill=PALE)
        for x, y in ((18, 12), (23, 13), (19, 18)):
            oval(d, (x, y, x+5, y+4), color, tone(color, -35))
        return image
    vertices = ((8, 22),(8, 14),(13, 8),(22, 10),(25, 17),(22, 23),(13, 25))
    d.polygon(vertices, fill=color, outline=DARK_WOOD)
    d.line((12, 13, 16, 11, 20, 13), fill=tone(color, 58), width=2)
    for _ in range(7):
        d.point((rng.randrange(11, 21), rng.randrange(14, 22)), tone(color, 32))
    return image
