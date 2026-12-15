"""Walkable maps, collision, exits and event positions. Coordinates are x, y."""

from copy import deepcopy
from random import Random

NEIGHBORS = ((1, 0), (-1, 0), (0, 1), (0, -1))
LEGACY_TILES = (
    "grass", "border", "soil", "field", "tree", "rock", "weed", "water", "river", "sea",
    "dirt", "bridge", "damaged_bridge", "house", "door", "shipping_box", "sign",
    "seed_stall", "animal_stall", "furniture_stall", "clinic", "rest_house", "store_67",
    "fisher", "carpenter",
)
LEGACY_WALK = frozenset({0, 2, 3, 6, 10, 11, 14})


class Map:
    def __init__(self, key, name, width, height, terrain="grass", indoor=False, environment="rural"):
        self.id = key
        self.name = name
        self.width = width
        self.height = height
        border = "wall" if indoor else "border"
        self.ground = [[terrain if 0 < x < width-1 and 0 < y < height-1 else border
                        for x in range(width)] for y in range(height)]
        self.collision = [[int(x in {0,width-1} or y in {0,height-1}) for x in range(width)]
                          for y in range(height)]
        self.decor = []
        self.points = []
        self.exits = []
        self.variants = {}
        self.indoor = indoor
        self.environment = environment
        self.legacy = None

    def rect(self, x, y, w, h, ground, solid=None):
        for i in range(y, y+h):
            for j in range(x, x+w):
                self.ground[i][j] = ground
                if solid is not None:
                    self.collision[i][j] = int(solid)

    def road(self, points, ground="dirt", width=1):
        for (x, y), (ex, ey) in zip(points, points[1:]):
            assert x == ex or y == ey, (self.id, points)
            for j in range(min(x, ex), max(x, ex)+1):
                for i in range(min(y, ey), max(y, ey)+1):
                    self.rect(j, i, width, width, ground, False)

    def prop(self, asset, x, y, *, blocks=False, layer="objects", state=None, variant=None):
        item = {"asset": asset, "cell": [x, y], "layer": layer}
        if state:
            item["state"] = state
        if variant:
            item["variant"] = variant
        self.decor.append(item)
        if blocks:
            self.collision[y][x] = 1

    def place_building(self, asset, door, footprint, *, state="day"):
        x, y = door
        fx, fy, fw, fh = footprint
        self.prop("building." + asset, x, y-1, layer="objects", state=state)
        for i in range(fy, fy+fh):
            for j in range(fx, fx+fw):
                self.collision[i][j] = 1
        self.collision[y][x] = 0

    def interact(self, key, action, target, approach=None, **data):
        self.points.append({
            "id": key, "action": action, "target": list(target),
            "approach": [list(point) for point in (approach or (target,))], **data,
        })

    def variant(self, key, *, cells=(), hide=(), add=(), note="", requires=()):
        self.variants[key] = {
            "cells": cells, "hide": hide, "add": add, "description": note, "requires": requires,
        }

    def tree(self, x, y, kind="banyan", blocks=True):
        self.prop("tree."+kind, x, y, blocks=blocks, layer="overhang")

    def export(self):
        data = {
            "format": "newmoon.map.v1", "id": self.id, "name": self.name,
            "tile_px": 32, "size": [self.width, self.height], "indoor": self.indoor,
            "environment": self.environment, "layers": {
                "ground": self.ground, "objects": [item for item in self.decor if item["layer"] == "objects"],
                "overhang": [item for item in self.decor if item["layer"] == "overhang"],
                "floor_detail": [item for item in self.decor if item["layer"] == "floor_detail"],
            },
            "collision": self.collision, "interactions": self.points, "exits": self.exits,
            "variants": self.variants,
        }
        if self.legacy is not None:
            data["legacy_tile_ids"] = self.legacy
            data["legacy_tile_names"] = LEGACY_TILES
        return data

    def dress(self):
        if self.indoor:
            return
        protected = {tuple(item["cell"]) for item in self.decor+self.exits}
        protected.update(tuple(item["target"]) for item in self.points)
        protected.update(tuple(point) for item in self.points for point in item["approach"])
        random = Random(self.id)
        for y in range(1,self.height-1):
            for x in range(1,self.width-1):
                if (x,y) in protected or self.collision[y][x]:
                    continue
                kind = self.ground[y][x]
                if kind not in {"grass","sand"}:
                    continue
                near_edge = x in {1,2,self.width-2,self.width-3} or y in {1,2,self.height-2,self.height-3}
                if random.random() > (0.31 if near_edge else 0.13):
                    continue
                if kind=="sand":
                    art=random.choice(("shell","rock","reeds"))
                else:
                    art=random.choice(("flowers","weed","shrub","flowers","reeds"))
                self.prop("prop."+art,x,y,layer="floor_detail")


def link(areas, aid, acell, bid, bcell, *, when=None, kind="path"):
    for src, target, here, there in ((aid,bid,acell,bcell), (bid,aid,bcell,acell)):
        exit_data = {"id": f"{src}_to_{target}", "cell": list(here), "to": target,
                     "spawn": list(there), "facing": "south", "kind": kind}
        if when:
            exit_data["requires"] = when
        areas[src].exits.append(exit_data)


def delta(x, y, ground, collision):
    return {"cell": [x, y], "ground": ground, "collision": collision}


def object_at(key, x, y, layer="objects"):
    return {"asset": key, "cell": [x, y], "layer": layer}


def first_week():
    area = Map("week1", "第一週・現有合併地圖", 26, 16)
    grid = [[0]*26 for _ in range(16)]
    for y in range(16):
        for x in range(26):
            if x in (0,25) or y in (0,15):
                code = 1
            elif x >= 21 and y >= 13:
                code = 9
            elif x >= 23 and y >= 9:
                code = 8
            elif y in (9,11,12):
                code = 10
            elif x >= 12 and y == 8:
                code = 1
            elif x == 11 and y < 9:
                code = 7
            elif 2 <= x <= 9 and 4 <= y <= 7:
                code = 3
            elif 2 <= x <= 5 and y in (1,2):
                code = 13
            else:
                code = 0
            grid[y][x] = code
    for y in (4,5):
        for x in (3,4,5):
            grid[y][x] = 2
    for code, coords in {
        4: ((7,2),(9,2),(9,4),(2,6),(8,7),(13,2),(16,2),(19,2),(22,2),(24,4),(15,5),(18,6),(22,6)),
        5: ((8,4),(8,6),(9,6),(16,4),(21,5)),
        6: ((6,4),(6,6),(7,5),(2,7),(10,5),(15,3),(20,6)),
        14: ((3,3),), 15: ((5,3),), 24: ((10,6),), 12: ((11,7),), 11: ((11,9),),
        16: ((3,10),), 17: ((5,10),), 18: ((7,10),), 19: ((9,10),), 20: ((13,10),),
        21: ((15,10),), 22: ((18,10),), 23: ((22,11),),
    }.items():
        for x,y in coords:
            grid[y][x] = code
    ground_codes = {0:"grass",1:"border",2:"soil",3:"field",7:"water",8:"river",9:"sea",
                    10:"dirt",11:"dirt",12:"water",13:"grass",14:"dirt"}
    for y,row in enumerate(grid):
        for x,code in enumerate(row):
            area.ground[y][x] = ground_codes.get(code, "field" if 2<=x<=9 and 4<=y<=7 else "grass")
            area.collision[y][x] = int(code not in LEGACY_WALK)
            key = LEGACY_TILES[code]
            if code == 4:
                area.tree(x, y, "pine" if x >= 12 and (x+y)%2 == 0 else "banyan")
            if code in {5,6,11,12,15,16}:
                area.prop("prop."+key, x, y, layer="floor_detail" if code in {11,12} else "objects")
            if 17 <= code <= 22:
                area.prop("building."+key, x, y)
                if code in {20,21}:
                    area.decor[-1]["scale"] = 0.76
            if code in {23,24}:
                area.prop("actor."+key, x, y)
    area.prop("building.farmhouse", 3, 2)
    area.legacy = grid
    area.interact("intro_start", "spawn", (15,9), facing="south", day=2, minute=960)
    area.interact("overnight", "spawn", (3,3), facing="south")
    for key, action, target, approach, details in (
        ("farmhouse_door","panel.home",(3,3),((3,3),(3,4)),{}),
        ("shipping_box","panel.shipping",(5,3),((4,3),(6,3),(5,4)),{}),
        ("repair_bridge","panel.carpenter",(10,6),((10,7),(9,6),(10,5)),{"day_from":4,"requires_items":{"wood":8,"stone":4}}),
        ("broken_bridge","panel.carpenter",(11,7),((10,7),(12,7)),{"variant":"bridge_repaired","before":True}),
        ("market_notice","panel.notice",(3,10),((3,9),(3,11)),{}),
        ("seed_stall","panel.seeds",(5,10),((5,9),(5,11)),{"days":[3,4,5],"minutes":[540,960]}),
        ("animal_stall","panel.animals",(7,10),((7,9),(7,11)),{"days":[3,4,5],"minutes":[540,960]}),
        ("furniture_stall","panel.furniture",(9,10),((9,9),(9,11)),{"rule":"furniture_day","minutes":[540,960]}),
        ("clinic","panel.clinic",(13,10),((13,9),(13,11)),{"minutes":[540,1020]}),
        ("grandma","panel.grandma",(15,10),((15,9),(15,11)),{"minutes":[600,1020],"memory_day_from":7}),
        ("store_67","panel.store",(18,10),((18,9),(18,11)),{"minutes":[420,1380],"delivery_day_from":5}),
        ("fisher","panel.fisher",(22,11),((22,10),(22,12),(21,11)),{}),
        ("creek_fishing","fish.creek",(11,5),((10,5),(12,5)),{}),
        ("river_fishing","fish.river",(23,12),((22,12),),{}),
        ("sea_fishing","fish.sea",(21,13),((21,12),(20,13)),{}),
    ):
        valid = tuple((x,y) for x,y in approach if not area.collision[y][x])
        area.interact(key,action,target,valid,**details)
    for n,xy in enumerate(((14,7),(18,4),(22,5)),1):
        area.interact(f"mudling_spawn_{n}","monster.spawn",xy,actor="mudling",from_minute=1200,
                      gentle=n==1)
    area.variant("bridge_repaired", cells=(delta(11,7,"dirt",0),),
                 hide=(object_at("prop.damaged_bridge",11,7,"floor_detail"),),
                 add=(object_at("prop.bridge",11,7,"floor_detail"),),
                 note="只替換原本待修木橋，南邊通鎮的橋保留。", requires=("REPAIRED",))
    area.variant("market_closed", hide=tuple(object_at("building."+key,x,10)
                 for key,x in (("seed_stall",5),("animal_stall",7),("furniture_stall",9))),
                 add=tuple({**object_at("building."+key,x,10),"state":"closed"}
                 for key,x in (("seed_stall",5),("animal_stall",7),("furniture_stall",9))),
                 note="視覺收攤，碰撞照舊。", requires=("market_closed",))
    area.variant("furniture_closed", hide=(object_at("building.furniture_stall",9,10),),
                 add=({**object_at("building.furniture_stall",9,10),"state":"closed"},),
                 note="前三天中只有安排的那天開家具攤。", requires=("not_furniture_day",))
    return area


def farmhouse_area():
    a = Map("farm", "農舍、農田與溪流", 27, 20)
    a.rect(16,1,2,18,"water",True)
    a.rect(3,7,10,6,"field",False)
    a.rect(5,9,4,2,"soil",False)
    a.road(((12,4),(12,6),(5,6),(5,4)))
    a.road(((12,6),(15,6),(15,14),(10,14),(10,18)))
    a.road(((18,10),(22,10),(22,6),(25,6)))
    a.road(((7,3),(2,3),(2,5)))
    a.place_building("farmhouse",(5,5),(4,2,4,3))
    for x,y,kind in ((8,4,"mailbox"),(9,5,"shipping_box"),(5,7,"chest"),(7,7,"rain_barrel"),
                     (7,15,"fence"),(8,15,"fence"),(6,15,"fence"),(15,8,"streetlamp")):
        a.prop("prop."+kind,x,y,blocks=kind not in {"streetlamp"})
    for x,y,kind in ((2,2,"fruit"),(5,15,"fruit"),(4,16,"fruit"),(20,4,"banyan"),
                     (23,5,"banyan"),(21,12,"pine"),(19,14,"pine"),(3,11,"fruit"),(14,3,"banyan")):
        a.tree(x,y,kind)
    for x,y,kind in ((11,8,"weed"),(10,9,"rock"),(14,5,"flowers"),(15,11,"reeds"),
                     (18,12,"reeds"),(15,16,"reeds"),(2,13,"flowers"),(13,18,"flowers")):
        a.prop("prop."+kind,x,y,blocks=kind=="rock")
    for x in (16,17):
        a.prop("prop.damaged_bridge",x,10,layer="floor_detail")
    a.interact("shipping_box","panel.shipping",(9,5),((9,6),))
    a.interact("tools","inventory.tools",(5,7),((5,6),(6,7)))
    a.interact("creek_fishing","fish.creek",(16,8),((15,8),))
    a.interact("bridge_work","quest.repair_bridge",(16,10),((15,10),))
    a.interact("first_lamp","event.bridge_light",(15,8))
    a.interact("spring_visit","event.grandma_spring_visit",(6,6))
    a.interact("coop_slot","build.coop",(4,14))
    a.interact("barn_slot","build.barn",(7,14))
    a.interact("glasshouse_slot","build.glasshouse",(11,16))
    a.variant("bridge_repaired",cells=tuple(delta(x,10,"dirt",0) for x in (16,17)),
              hide=tuple(object_at("prop.damaged_bridge",x,10,"floor_detail") for x in (16,17)),
              add=tuple(object_at("prop.bridge",x,10,"floor_detail") for x in (16,17)),
              note="修完才接通東岸。",requires=("bridge_repaired",))
    for state,asset,door,footprint in (
        ("coop_built","coop",(4,14),(3,12,3,2)),
        ("barn_built","barn",(7,14),(6,12,3,2)),
        ("glasshouse_built","glasshouse",(11,16),(10,13,3,3)),
    ):
        x,y=door
        fx,fy,fw,fh=footprint
        a.variant(state,cells=tuple(delta(j,i,a.ground[i][j],1)
                    for i in range(fy,fy+fh) for j in range(fx,fx+fw)),
                  add=(object_at("building."+asset,x,y-1),),note="擴建後顯示並啟用門口。",
                  requires=(state,))
    a.variant("heavy_rain",cells=(delta(15,16,"water",1),delta(15,17,"water",1)),
              note="水位上升，封閉低處採集點，岸上所有主路維持可通行。",
              requires=("heavy_rain",))
    return a


def outdoors():
    areas = {}
    def create(key, name, size, ground="grass", environment="rural"):
        a = Map(key,name,*size,terrain=ground,environment=environment)
        areas[key] = a
        return a

    areas["farm"] = farmhouse_area()
    a = create("station","田間車站與稻埂",(19,13))
    a.rect(1,2,17,2,"paving",True)
    for x in range(1,18):
        a.prop("prop.rail_fence",x,2,layer="floor_detail")
    a.road(((9,6),(9,9),(17,9),(17,11)),width=1)
    a.road(((4,11),(4,9),(9,9)))
    a.place_building("station",(9,6),(7,3,4,3))
    a.interact("platform","scene.station_arrival",(8,6))
    a.interact("parcel","event.grandma_parcel",(10,7))
    a.interact("visitor","npc.visitor",(13,9),((12,9),))
    a.rect(12,5,5,2,"field",False)
    a.tree(2,5,"fruit")
    a.tree(15,7)
    a.prop("prop.sign",6,8,blocks=True)

    a = create("plaza","中央廣場、三攤與 67",(25,17),"grass","town")
    a.rect(3,3,19,11,"paving",False)
    a.road(((11,1),(11,3)),ground="paving")
    a.road(((4,15),(4,12)),ground="paving")
    a.road(((20,13),(20,15)),ground="paving")
    a.road(((23,11),(19,11)),ground="paving")
    for key,x in (("seed_stall",7),("animal_stall",11),("furniture_stall",15)):
        a.prop("building."+key,x,5,blocks=True)
        a.interact(key,"panel."+key,(x,5),((x,6),),minutes=(540,960),weekdays=(3,4,5),
                   furniture_day=key=="furniture_stall")
    a.place_building("store_67",(19,6),(18,3,4,3))
    a.prop("prop.sign",10,9,blocks=True)
    a.prop("prop.bench",17,7,blocks=True)
    a.prop("prop.bench",12,11,blocks=True)
    a.prop("prop.planter",4,4,blocks=True)
    a.prop("prop.planter",20,12,blocks=True)
    a.prop("prop.streetlamp",5,11)
    a.prop("prop.streetlamp",18,10)
    a.tree(3,8)
    a.tree(22,7)
    a.tree(3,13,"fruit")
    a.tree(22,1,"fruit")
    a.tree(13,10)
    a.interact("notices","panel.notice",(10,9),((10,10),))
    a.interact("store_delivery","event.seed_delivery",(19,6),minutes=(420,1380))
    a.interact("spring_swap","festival.spring_swap",(9,11),season="spring",day=21)
    a.interact("harvest_banquet","festival.harvest_banquet",(12,12),season="autumn",day=22)
    a.interact("public_bench","event.public_bench",(13,11))
    a.interact("zine","event.zine_issue",(20,7))
    a.interact("compare_berries","event.seed_tasting",(9,7))
    a.interact("photo_demonstration","event.autumn_photo_menu",(12,7))
    a.variant("market_closed",hide=tuple(object_at("building."+key,x,5)
              for key,x in (("seed_stall",7),("animal_stall",11),("furniture_stall",15))),
              add=tuple({**object_at("building."+key,x,5),"state":"closed"}
              for key,x in (("seed_stall",7),("animal_stall",11),("furniture_stall",15))),
              note="平日休市。",requires=("market_closed",))
    a.variant("market_canopy",add=(object_at("prop.market_canopy",10,6,"overhang"),),
              note="完工雨棚覆蓋攤前，維持下方通行。",requires=("market_canopy_built",))
    a.variant("public_bench_built",add=(object_at("prop.bench",13,11),),
              note="明珠做好的公用長凳。",requires=("public_bench_built",))
    for key,assets in (("spring_swap",("seed_bag","planter")),("harvest_banquet",("table","festival_food"))):
        a.variant(key,add=tuple(object_at("prop."+name,8+i*2,10) for i,name in enumerate(assets)),
                  note="節日佈置。",requires=(key,))

    a = create("clinic_lane","診所、休養小屋與民宅巷",(22,15),"grass","town")
    a.road(((1,10),(20,10)),ground="paving",width=2)
    a.road(((5,10),(5,6)),ground="paving")
    a.road(((10,10),(10,7)),ground="paving")
    a.road(((16,10),(16,7)),ground="paving")
    a.place_building("clinic",(5,6),(4,3,4,3))
    a.place_building("rest_house",(10,7),(9,4,3,3))
    a.place_building("lin_house",(16,7),(15,4,3,3))
    a.rect(3,3,1,2,"soil",False)
    a.tree(13,5,"banyan")
    a.prop("prop.bench",12,7,blocks=True)
    a.prop("prop.planter",6,5,blocks=True)
    a.prop("prop.streetlamp",2,9)
    a.prop("prop.streetlamp",18,10)
    a.interact("clinic_plot","event.clinic_garden",(3,4),((3,5),))
    a.interact("grandma_visit","event.grandma_visit",(10,7),minutes=(600,1020))
    a.interact("clinic_counter","panel.clinic",(5,6),minutes=(540,1020))
    a.interact("clinic_rescue","spawn.clinic",(5,7),facing="south")
    a.interact("dropoff","scene.arrival_rest",(10,8))
    a.variant("clinic_garden",add=(object_at("crop.cabbage.ripe",3,3,"floor_detail"),
                                  object_at("crop.carrot.ripe",3,4,"floor_detail")),
              note="整理過後庭菜圃。",requires=("clinic_garden_restored",))

    a = create("residential","市場後巷、鄭家與許家",(18,14),"grass","town")
    a.road(((5,12),(5,8),(14,8),(14,12)),ground="paving")
    a.place_building("hsu_house",(5,7),(4,4,3,3))
    a.place_building("cheng_house",(13,7),(12,4,3,3))
    a.tree(8,5,"fruit")
    a.tree(16,8)
    a.interact("sort_seeds","event.seed_friendship",(6,8))
    a.interact("zine_draft","event.zine_draft",(12,8))

    a = create("estates","鎮長別墅、前廊與面海庭園",(19,15),"grass","town")
    a.road(((8,1),(8,5),(13,5),(13,11),(8,11),(8,8)),ground="paving")
    a.road(((13,11),(17,11)),ground="paving")
    a.place_building("villa",(8,8),(6,5,4,3))
    a.tree(4,6)
    a.tree(15,7,"fruit")
    a.prop("prop.streetlamp",9,9)
    a.interact("group_photo","event.villa_group_photo",(8,9))
    a.interact("rain_porch","event.porch_shelter",(9,8))
    a.interact("project_commit","event.public_works_material",(11,9))

    a = create("woods","溪橋東岸、明珠家與林地",(24,17))
    a.road(((1,8),(8,8),(8,5),(14,5),(14,2),(20,2)))
    a.road(((8,8),(8,13),(22,13)))
    a.place_building("wu_house",(14,11),(13,8,3,3))
    a.road(((14,11),(14,13)))
    for x,y in ((4,4),(8,3),(9,6),(21,6),(18,3),(11,10),(14,14),(18,11),(21,15)):
        a.tree(x,y,"pine" if x%2 else "banyan")
    for x,y in ((17,6),(19,8),(5,12),(16,12)):
        a.prop("prop.rock",x,y,blocks=True)
    a.interact("woodwork","event.public_bench_material",(14,12))
    a.interact("dark_spawn_mud","monster.spawn",(19,6),actor="mudling",from_minute=1200)
    a.interact("dark_spawn_reed","monster.spawn",(18,10),actor="reedshade",from_minute=1200)
    a.interact("forage","forage.woodland",(7,10))
    a.variant("trail_lamps",add=tuple(object_at("prop.streetlamp",x,12) for x in (9,12,18,22)),
              note="已點亮的林緣安全路段，黑暗採集區仍可探索。",requires=("trail_lamps",))

    a = create("riverside","鎮河、橋下、草岸與深潭",(24,17))
    a.rect(12,1,5,15,"river",True)
    a.rect(12,5,3,3,"deep_water",True)
    a.road(((1,7),(8,7),(8,9),(23,9)),width=1)
    a.road(((10,9),(10,13),(10,15)))
    a.road(((20,9),(20,4),(22,4)))
    for x in range(12,17):
        a.prop("prop.bridge",x,9,layer="floor_detail")
        a.ground[9][x] = "wood"
    for x,y in ((11,4),(11,10),(17,5),(17,12),(18,2)):
        a.prop("prop.reeds",x,y)
    a.tree(5,3)
    a.tree(20,12,"fruit")
    a.interact("under_bridge","fish.river",(12,8),((11,8),))
    a.interact("grass_bank","fish.river",(12,11),((11,11),))
    a.interact("deep_pool","fish.deep_pool",(12,6),((11,6),))
    a.interact("net_mend","npc.fisher",(10,11))
    a.interact("night_market","festival.night_market",(7,9),season="summer",day=20)
    a.interact("grandma_spot","event.old_fishing_spot",(11,12))
    a.interact("flooded_forage","forage.river",(11,14))
    a.interact("basket_after_rain","quest.flood_basket",(11,10))
    a.interact("river_photo","event.zine_photo_river",(9,9))
    a.variant("heavy_rain",cells=(delta(11,14,"water",1),delta(11,15,"water",1)),
              note="暴雨時封閉低岸，主路仍可走。",requires=("heavy_rain",))
    a.variant("boardwalk_built",cells=tuple(delta(11,y,"wood",0) for y in range(10,14)),
              add=tuple(object_at("prop.boardwalk",11,y,"floor_detail") for y in range(10,14)),
              note="完工木棧道。",requires=("boardwalk_built",))
    a.variant("night_market",add=tuple(object_at("prop.lantern",x,8) for x in (4,6,9,11)),
              note="河岸晚市燈和臨時佈置。",requires=("summer_day20",))

    a = create("harbor","碼頭、沙岸、防波堤與潮間帶",(27,19),"sand","coast")
    a.rect(16,1,10,17,"sea",True)
    a.rect(10,12,16,6,"sea",True)
    a.road(((2,7),(12,7),(12,10),(18,10),(18,7),(22,7)),ground="wood")
    a.road(((13,2),(13,7),(12,7)),ground="dirt")
    a.road(((8,3),(8,7),(8,16)),ground="dirt")
    a.road(((2,12),(8,12)),ground="dirt")
    for x in range(18,24):
        if x>18:
            a.rect(x,12,1,1,"rock_under",True)
        a.prop("prop.breakwater",x,12,layer="floor_detail")
    a.road(((18,10),(18,12),(22,12)),ground="rock_under")
    a.place_building("cai_house",(8,6),(7,3,3,3))
    a.prop("building.harbor_shed",11,5,blocks=True)
    for x,y,kind in ((4,5,"banyan"),(4,10,"fruit"),(10,3,"pine"),(15,2,"pine"),(12,6,"banyan")):
        a.tree(x,y,kind)
    for x,y,key in ((11,8,"crate"),(9,10,"net"),(15,9,"bollard"),(16,9,"ropes"),
                    (18,11,"bollard"),(20,6,"bollard"),(22,8,"bollard"),(15,10,"lantern_off"),
                    (13,7,"fence"),(14,6,"breakwater"),(15,6,"breakwater"),(14,5,"breakwater")):
        a.prop("prop."+key,x,y)
    for x,y in ((17,6),(21,9),(17,13)):
        a.prop("prop.boat",x,y,layer="floor_detail")
    for x,y in ((6,13),(9,14),(12,11),(15,11)):
        a.prop("prop.shell",x,y,layer="floor_detail")
    a.interact("pier_fish","fish.sea",(19,10),((18,10),))
    a.interact("breakwater_fish","fish.moon_snapper",(23,12),((22,12),))
    a.interact("shore_forage","forage.shore",(8,14))
    a.interact("tidal_forage","forage.tidepool",(12,13),((9,13),),requires="low_tide")
    a.interact("fisher_photo","event.fishers_photo",(12,9))
    a.interact("winter_lighting","festival.winter_lighting",(13,10),season="winter",day=22)
    a.interact("grandma_final","event.grandma_winter",(10,9))
    a.interact("finish_year","event.finish_year",(9,11),season="winter",day=22)
    a.interact("crab_spawn","monster.spawn",(8,14),actor="bubblecrab",from_minute=1200)
    a.variant("low_tide",cells=tuple(delta(x,y,"sand",0) for y in (12,13,14) for x in (10,11,12)),
              add=tuple(object_at("prop.shell",x,13,"floor_detail") for x in (10,12)),
              note="退潮沙路與岩槽。",requires=("low_tide",))
    a.variant("port_lamps_built",add=tuple(object_at("prop.streetlamp",x,10) for x in (12,15,18)),
              note="完成居民公共工程後點亮港邊道路。",requires=("port_lamps_built",))
    a.variant("winter_lighting",add=tuple(object_at("prop.lantern",x,9) for x in (11,12,13,14,15)),
              note="冬至點燈佈置，與港邊工程獨立。",requires=("winter_day22",))

    a = create("waterway","上游舊水道、採石區、舊水門",(23,17),"grass","upstream")
    a.rect(9,1,4,15,"water",True)
    a.road(((4,15),(4,8),(16,8),(16,14)))
    a.road(((16,8),(17,8),(17,4),(20,4)))
    for x in (9,10,11,12):
        a.prop("prop.bridge",x,8,layer="floor_detail")
        a.ground[8][x] = "wood"
    a.prop("building.sluice",11,4,layer="overhang")
    for x,y in ((3,4),(15,6),(18,11),(19,13),(20,9),(6,5),(8,11)):
        a.prop("prop.rock",x,y,blocks=True)
    for x,y in ((4,3),(5,5),(19,3),(21,6),(15,13),(2,12)):
        a.tree(x,y,"pine")
    a.interact("sluice_marks","quest.sluice_mark",(11,5),((8,5),))
    a.interact("old_iron","forage.iron_sign",(8,7))
    a.interact("quarry","forage.stone",(19,13),((18,13),))
    a.interact("flood_debris","quest.clear_sluice",(13,6))
    a.interact("night_dew","forage.moon_dew",(18,10))
    a.interact("old_gate_parts","quest.sluice_parts",(16,6))
    a.interact("old_gate_meeting","event.mayor_and_fisher_gate",(15,8))
    a.interact("reed_spawn","monster.spawn",(18,12),actor="reedshade",from_minute=1200)
    a.variant("sluice_repaired",add=(object_at("prop.rail_fence",14,7),),
              note="開啟回鎮的小徑，走現有可通行路。",requires=("sluice_repaired",))
    a.variant("heavy_rain",cells=(delta(8,7,"water",1),delta(13,6,"water",1)),
              note="暴雨前後採集點重新開放。",requires=("heavy_rain",))
    return areas


ROOMS = {
    # title, exterior, outside door, floor, room props before the common door
    "farmhouse_in": ("農舍室內","farm",(5,5),"floor",
                     (("bed",2,3),("wardrobe",4,2),("table",7,4),("chair",8,5),("chest",2,6),("counter",9,2))),
    "clinic_in": ("診所室內","clinic_lane",(5,6),"terrazzo",
                  (("exam_bed",2,3),("shelf",8,2),("counter",8,4),("chair",2,6),("display_case",9,3))),
    "rest_in": ("休養小屋室內","clinic_lane",(10,7),"floor",
                (("bed",2,3),("tea",6,3),("table",6,4),("chair",7,4),("shelf",2,6))),
    "store_in": ("67 店內","plaza",(19,6),"terrazzo",
                 (("shelf",2,2),("shelf",2,4),("shelf",9,2),("shelf",9,4),("counter",7,4),("drink_case",8,2))),
    "villa_in": ("鎮長別墅・一樓","estates",(8,8),"terrazzo",
                 (("display_case",2,3),("table",7,3),("bench",7,6),("shelf",9,2),("photo",5,2))),
    "lin_in": ("林家室內","clinic_lane",(16,7),"floor",
               (("bed",2,2),("wardrobe",4,2),("table",8,4),("planter",9,7),("tea",3,5))),
    "cai_in": ("蔡家室內","harbor",(8,6),"floor",
               (("bed",2,2),("net",4,2),("table",8,4),("ropes",8,7),("photo",3,5))),
    "wu_in": ("吳家與木工作區","woods",(14,11),"floor",
              (("bed",2,2),("workbench",4,2),("workbench",8,3),("wood",9,6),("chair",3,6))),
    "hsu_in": ("許家室內","residential",(5,7),"floor",
               (("bed",2,2),("shelf",4,2),("table",8,4),("seed_bag",8,6),("planter",3,5))),
    "cheng_in": ("鄭家室內","residential",(13,7),"terrazzo",
                 (("bed",2,2),("wardrobe",4,2),("table",8,4),("camera",8,6),("photo_book",4,5))),
    "station_in": ("田間車站室內","station",(9,6),"terrazzo",
                   (("counter",3,3),("bench",8,5),("parcel",3,4),("rail_sign",8,3))),
    "coop_in": ("小禽舍室內","farm",(4,14),"floor",
                (("trough",2,3),("egg",8,2),("shelf",8,3),("hay",2,6))),
    "barn_in": ("小畜棚室內","farm",(7,14),"floor",
                (("trough",2,3),("trough",3,3),("hay",8,3),("milk",8,6))),
    "glasshouse_in": ("玻璃棚室內","farm",(11,16),"terrazzo",
                      (("rain_barrel",2,3),("pump",2,6),("planter",8,2),("planter",9,2))),
}

ROOM_EVENTS = {
    "farmhouse_in": (("sleep","panel.sleep",(2,3),(3,3)),("diary_table","panel.diary",(7,4),(7,5)),
                     ("diary_ticket","event.ticket_drawer",(7,4),(6,4)),("kitchen","panel.cooking",(9,2),(9,3))),
    "clinic_in": (("supplies","panel.clinic",(8,4),(7,4)),("rescue","spawn.clinic",(4,5),(4,5))),
    "rest_in": (("visit","panel.grandma",(2,3),(3,3)),("tea","event.grandma_tea",(6,4),(6,5))),
    "store_in": (("checkout","panel.store",(7,4),(7,5)),("delivery","event.seed_delivery",(7,4),(6,4))),
    "villa_in": (("public_works","panel.public_works",(7,3),(7,4)),
                 ("old_photos","event.photos",(5,2),(5,3)),("relic_case","panel.relics",(2,3),(3,3))),
    "lin_in": (("garden_soup","event.lin_soup",(8,4),(8,5)),),
    "cai_in": (("old_photo","event.fishers_photo",(3,5),(3,6)),),
    "wu_in": (("tool_upgrade","panel.tool_upgrade",(4,2),(4,3)),),
    "hsu_in": (("seed_letter","event.seed_letter",(8,4),(8,5)),),
    "cheng_in": (("zine_layout","event.zine_layout",(8,4),(8,5)),),
    "station_in": (("parcel","event.grandma_parcel",(3,4),(4,4)),),
    "coop_in": (("feed","panel.feed_poultry",(2,3),(3,3)),("collect_egg","farm.egg",(8,2),(8,2))),
    "barn_in": (("feed","panel.feed_livestock",(3,3),(4,3)),("collect_milk","farm.milk",(8,6),(8,6))),
    "glasshouse_in": (("water_pump","farm.refill",(2,6),(3,6)),("planting","farm.glasshouse",(7,5),(7,5))),
}


def add_interiors(areas):
    for key,(title, outside, door, ground, props) in ROOMS.items():
        a = Map(key,title,12,10,terrain=ground,indoor=True,environment="room")
        areas[key] = a
        a.prop("prop.mat",5,8,layer="floor_detail")
        a.prop("prop.lamp",5,2)
        approach = (5,8)
        for asset,x,y in props:
            a.prop("prop."+asset,x,y,blocks=asset in {"bed","wardrobe","exam_bed","table","counter","shelf","display_case",
                                                       "chair","bench","planter","workbench","trough","pump","rain_barrel"})
        for point,action,target,stand in ROOM_EVENTS[key]:
            a.interact(point,action,target,(stand,))
        flags = {"coop_in":"coop_built","barn_in":"barn_built","glasshouse_in":"glasshouse_built"}
        if outside in {"clinic_lane","residential","harbor","woods"} and key.endswith("_in") and key not in {"clinic_in","rest_in"}:
            flags[key] = f"invited_{key.removesuffix('_in')}"
        if key == "rest_in":
            flags[key] = "grandma_present"
        link(areas,outside,door,key,approach,when=flags.get(key),kind="door")
        if key == "farmhouse_in":
            for name, additions in {
                "kitchen_renovated":(object_at("prop.stove",9,3),object_at("prop.counter",8,2)),
                "bought_rattan_chair":(object_at("prop.rattan_chair",8,5),),
                "bought_floral_tablecloth":(object_at("prop.tablecloth",7,4,"overhang"),),
                "bought_glass_lamp":(object_at("prop.glass_lamp",7,4,"overhang"),),
            }.items():
                a.variant(name,add=additions,note="農舍室內的可購買或整修配件。",requires=(name,))
        if key == "glasshouse_in":
            a.rect(5,3,3,4,"soil",False)
        if key == "villa_in":
            a.rect(8,6,3,2,"paving",False)
            a.prop("prop.rail_fence",10,7,layer="overhang")
            a.interact("sea_balcony","event.sea_view",(9,7))


def world_maps():
    areas = outdoors()
    add_interiors(areas)
    add = lambda a, ac, b, bc, **kwargs: link(areas,a,ac,b,bc,**kwargs)
    add("farm",(2,5),"station",(17,11))
    add("station",(4,11),"plaza",(4,15))
    add("farm",(10,18),"plaza",(11,1))
    add("farm",(25,6),"woods",(1,8),when="bridge_repaired")
    add("woods",(22,13),"riverside",(22,4))
    add("plaza",(23,11),"clinic_lane",(1,10))
    add("plaza",(18,2),"residential",(5,12))
    add("residential",(14,12),"clinic_lane",(18,9))
    add("plaza",(20,15),"estates",(8,1))
    add("clinic_lane",(20,10),"riverside",(1,7))
    add("riverside",(10,15),"harbor",(13,2))
    add("estates",(17,11),"harbor",(2,12))
    add("woods",(20,2),"waterway",(4,15),when="summer_open")
    add("waterway",(20,4),"riverside",(23,9),when="sluice_repaired")
    areas["week1"] = first_week()
    for area in areas.values():
        area.dress()
    return {key: deepcopy(area.export()) for key,area in areas.items()}
