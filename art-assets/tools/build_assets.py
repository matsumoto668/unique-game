"""Build the standalone sprite, building, scene and map packs with Pillow."""

import argparse
import json
from collections import Counter
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from maps import world_maps
from staging import data as staging_data
from pixel_art import (ACTORS, ANIMALS, BUILDINGS, CROPS, DIRECTIONS, MONSTERS, SEASONS,
                       TOOLS, bank_edge, building, canvas, creature, crop, icon, person, portrait, tile, tree)

ROOT = Path(__file__).resolve().parent.parent
SYMBOLS = {
    "rock":"石塊", "weed":"雜草", "reeds":"蘆葦", "shrub":"灌木", "flowers":"野花",
    "damaged_bridge":"待修木橋", "bridge":"木橋", "boardwalk":"木棧道", "fence":"木柵欄", "rail_fence":"鐵道或河岸欄杆",
    "breakwater":"消波護堤", "bed":"木床", "exam_bed":"診療床", "crate":"木箱", "shipping_box":"出貨箱",
    "wardrobe":"衣櫃", "stove":"廚房爐具", "shelf":"層架", "counter":"櫃台", "table":"木餐桌",
    "trough":"飼料槽", "bench":"公共長凳", "chair":"木椅", "chest":"工具箱", "sign":"公告欄",
    "mailbox":"信箱", "machine":"加工機機身", "mat":"門墊", "planter":"花盆", "rain_barrel":"蓄水桶",
    "pump":"取水泵", "display_case":"小展櫃", "workbench":"工作桌", "lamp":"暖燈", "lantern":"節慶燈",
    "streetlamp":"戶外路燈", "lantern_off":"未點燈", "boat":"漁船", "train":"高鐵分鏡側面",
    "rescue_car":"鎮長的車", "bicycle":"腳踏車", "foam":"水面波紋", "sparkle":"微光",
    "splash":"浮標與水花", "rain":"雨絲", "egg":"雞蛋", "duck_egg":"鴨蛋", "milk":"牛奶",
    "truffle":"松露", "shrimp":"溪蝦", "shell":"貝殼", "crab":"小螃蟹",
    "fish_bitterling":"苦花", "fish_silverback":"銀背魚", "fish_crucian":"鯽魚", "fish_river_shrimp":"河蝦",
    "fish_carp":"鯉魚", "fish_bass":"斑紋鱸", "fish_mackerel":"竹筴魚", "fish_squid":"花枝",
    "fish_moon_snapper":"月紋鯛", "letter":"阿嫲的信", "diary":"日記", "photo":"老照片",
    "map_scroll":"舊水道圖", "parcel":"阿嫲寄回的包裹", "seed_bag":"種子袋", "photo_book":"新月鎮小誌",
    "newspaper":"舊紙本", "ticket":"抽屜裡的舊車票", "key":"農舍鑰匙", "medicine":"生命藥",
    "tonic":"體力藥", "tea":"阿嫲的茶", "juice":"冬瓜茶", "coffee":"罐裝咖啡", "water_bottle":"無糖綠茶",
    "dew":"月露", "sea_glass":"海玻璃", "sun_glass":"日曬玻璃", "net":"漁網", "camera":"相機",
    "stamp":"印章", "film":"底片", "bollard":"繫船柱", "ropes":"船繩", "stone_weight":"市場秤錘", "rail_sign":"站牌",
    "wood":"木材", "fibre":"纖維", "iron_plate":"舊鐵牌", "pottery":"陶片", "hay":"乾草",
    "feed":"飼料", "driftwood":"漂流木", "wild_herb":"野菜", "spring_berries":"春季野莓",
    "summer_seaweed":"夏季海菜", "autumn_mushroom":"秋季野菇", "winter_driftwood":"冬季漂流木",
    "flour":"麵粉", "jam":"果醬", "cheese":"起司", "soup":"胡蘿蔔湯", "egg_roll":"高麗菜蛋捲",
    "strawberry_milk":"草莓牛奶", "fish_dish":"河魚料理", "festival_food":"收成宴餐盤",
    "bento_teriyaki":"照燒雞便當", "bento_dual":"炙燒雙拼便當", "bento_curry":"雞排咖哩便當",
    "bento_pepper":"椒鹽雞排便當", "bento_pork":"醬燒雞鹹豬肉便當", "drink_case":"冷藏飲料櫃",
    "rattan_chair":"藤椅", "tablecloth":"花布桌巾", "lattice_window":"木窗花", "terrazzo_table":"磨石子矮桌",
    "glass_lamp":"彩色玻璃桌燈", "grain_mill":"磨粉機", "jam_pot":"果醬鍋", "milk_churn":"乳品桶",
    "sprinkler":"灑水器", "market_canopy":"公共工程・市場雨棚", "harvest_bundle":"春苗交換束",
    "lunch_box":"料理便當盒", "cabbage_recipe":"秋季高麗菜食譜",
    "old_axe":"加固斧頭", "upgraded_can":"改良澆水壺", "strong_line":"耐拉釣線",
}
TOOL_ZH = dict(zip(TOOLS, ("鋤頭","種子","澆水壺","斧頭","十字鎬","鐮刀","釣竿","舊劍"), strict=True))
GROUND_IDS = ("grass","field","soil","wet_soil","dirt","paving","sand","water","river","sea",
              "deep_water","wood","floor","terrazzo","wall","border","rail","rock_under")
FIRST_ACTORS = set(ACTORS)-{"visitor","grandma_young","fisher_father","grandpa"}
FIRST_BUILDINGS = {"farmhouse","clinic","rest_house","store_67","seed_stall","animal_stall","furniture_stall",
                   "station","city_office"}
NPC_ANIMS = {
    "grandma": ("sit","tea","sleep","read"), "doctor": ("serve","read","sit"),
    "fisher": ("rod","mend_net"), "carpenter": ("repair","axe"), "seed_vendor": ("stock","shop"),
    "clerk": ("photo","stock","write"), "mayor": ("hand_key","read","sit"),
    "coworker": ("read",), "animal_vendor": ("shop",), "furniture_vendor": ("shop",),
    "visitor": ("travel",), "grandma_young": ("read",), "fisher_father": ("mend_net",),
    "grandpa": ("travel",),
}
PLAYER_ANIMS = TOOLS+("harvest","dodge","sit","sleep","read","hand_key")
SCENES = {
    "title_harbor": ("封面・港灣夜景","week1"),
    "intro_office": ("開場一・城裡辦公室","week1"),
    "intro_letter": ("開場二・阿嫲的信","week1"),
    "intro_parallel": ("開場三・兩地同時讀信","week1"),
    "intro_train": ("開場四・高鐵窗外","week1"),
    "intro_station": ("開場五・田間車站交鑰匙","week1"),
    "arrival_rest": ("農場首日・診所旁抵達","week1"),
    "recap": ("第一週結尾・翻開日記","week1"),
    "spring_visit": ("春末・阿嫲回農場","year1"),
    "summer_sluice": ("夏季・舊水道與暴雨","year1"),
    "autumn_photo": ("秋季・市場舊照片","year1"),
    "winter_final": ("冬至・港邊亮燈","year1"),
}
CUTSCENE_GENDER = {"intro_office","intro_parallel","intro_train","intro_station","arrival_rest","spring_visit","winter_final"}


def png(root, relative, image):
    filename = root/relative
    filename.parent.mkdir(parents=True,exist_ok=True)
    image.save(filename,optimize=False,compress_level=8)


def save_json(root, relative, data):
    filename = root/relative
    filename.parent.mkdir(parents=True,exist_ok=True)
    filename.write_text(json.dumps(data,ensure_ascii=False,separators=(",",":"))+"\n",encoding="utf-8")


class Pack:
    def __init__(self, out):
        self.out = out
        self.records = {}
        self.images = {}

    def add(self, key, name, family, image, *, anchor=None, scope="year1", **extras):
        assert key not in self.records, key
        directory = family+"/portraits" if key.startswith("portrait.") else family
        relative = directory+"/"+"-".join(key.split(".")[1:])+".png"
        assert all(record["path"]!=relative for record in self.records.values()), (key,relative)
        png(self.out,relative,image)
        w,h = image.size
        self.records[key] = {"name":name,"family":family,"path":relative,"size":[w,h],"scope":scope}
        if anchor is not None:
            self.records[key]["anchor"] = list(anchor)
        self.records[key].update(extras)
        self.images[key] = image

    def add_sheet(self,key,name,scope,clips,render,states):
        size = (40,48)
        width,height = size
        cols = max(states[clip] for clip in clips)
        image = canvas(width*cols+2*(cols+1),height*len(DIRECTIONS)*len(clips)+2*(len(DIRECTIONS)*len(clips)+1))
        frames = {}
        for index,clip in enumerate(clips):
            frames[clip] = {}
            for direction_index,direction in enumerate(DIRECTIONS):
                row = index*len(DIRECTIONS)+direction_index
                frames[clip][direction] = []
                for frame in range(states[clip]):
                    x,y = (width+2)*frame+2,(height+2)*row+2
                    image.alpha_composite(render(direction,clip,frame),(x,y))
                    frames[clip][direction].append([x,y,width,height])
        self.add(key,name,"characters",image,scope=scope,anchor=(20,43),frames=frames,footprint_px=[20,12],
                 durations_ms={action:(230 if action=="idle" else 110) for action in clips},
                 looping=[action for action in clips if action in {"walk","idle","swim"}])

    def object(self,key,season="spring",phase=None,state=None):
        record = self.records[key]
        if key.startswith("tree."):
            key = f"{key}.{season}"
            record = self.records[key]
        if key.startswith("building.") and state and state != "day":
            key = f"{key}.{state}"
            record = self.records[key]
        picture = self.images[key]
        if key.startswith("actor.") or key.startswith("creature."):
            clip = phase if phase in record["frames"] else "idle"
            x,y,w,h = record["frames"][clip]["south"][0]
            picture = picture.crop((x,y,x+w,y+h))
        return picture, record.get("anchor",(picture.width//2,picture.height))


def draw_special(key):
    if key == "market_canopy":
        image = canvas(144,68)
        d = ImageDraw.Draw(image)
        for x in (8,134):
            d.rectangle((x,18,x+3,64),fill="#546b67",outline="#3b5257")
        d.polygon(((4,34),(11,8),(130,8),(142,34)),fill="#759989",outline="#3b5257")
        for x in range(14,131,12):
            d.line((x,10,x,33),fill="#b7c59c",width=2)
        d.rectangle((4,33,142,41),fill="#a7c9b3",outline="#3e5b60")
        d.line((6,35,139,35),fill="#e9d2a1",width=2)
        return image
    if key in {"rattan_chair","terrazzo_table","glass_lamp","lattice_window","tablecloth","drink_case",
               "grain_mill","jam_pot","milk_churn","sprinkler","ticket","old_axe","upgraded_can","cabbage_recipe"}:
        alias = {"rattan_chair":"chair","terrazzo_table":"table","glass_lamp":"lamp","lattice_window":"shelf",
                 "tablecloth":"mat","drink_case":"display_case","grain_mill":"machine","jam_pot":"rain_barrel",
                 "milk_churn":"pump","sprinkler":"pump","ticket":"letter","old_axe":"axe",
                 "upgraded_can":"water","cabbage_recipe":"letter"}
        im=icon(alias[key])
        d=ImageDraw.Draw(im)
        specs = {
            "rattan_chair":((7,11,24,20),"#dbb16e"),"terrazzo_table":((3,10,28,15),"#dbd4b9"),
            "glass_lamp":((15,11,26,17),"#daad88"),"lattice_window":((8,8,24,20),"#d2ab82"),
            "tablecloth":((7,17,24,20),"#d98989"),"drink_case":((8,10,23,15),"#b4d2be"),
            "grain_mill":((12,7,20,15),"#e1c970"),"jam_pot":((9,8,24,15),"#ba6e6d"),
            "milk_churn":((11,8,18,18),"#ddd1a9"),"sprinkler":((5,10,26,13),"#9ac2b2"),
            "ticket":((8,11,22,17),"#dab880"),"old_axe":((18,7,23,10),"#dae5ad"),
            "upgraded_can":((11,15,16,19),"#a4c4be"),"cabbage_recipe":((9,13,21,18),"#a9af76"),
        }
        box,color = specs[key]
        d.rectangle(box,fill=color,outline="#79675b")
        return im
    return icon(key)


def sprite_assets(pack):
    for key,(name,*_) in ACTORS.items():
        scope = "week1" if key in FIRST_ACTORS else "year1"
        clips = ("idle","walk")+(PLAYER_ANIMS if key.startswith("player_") else NPC_ANIMS[key])
        states = {clip:2 if clip=="idle" else 4 for clip in clips}
        pack.add_sheet("actor."+key,name,scope,clips,
                       lambda direction,action,frame:person(key,direction,action,frame),states)
        pack.add("portrait."+key,name+"・對話肖像","characters",portrait(key),scope=scope,anchor=(40,79))
    for key,name in {**ANIMALS,**MONSTERS}.items():
        move = ("idle","walk","eat","sleep") if key in ANIMALS else ("idle","walk","warning","attack","hurt","vanish")
        if key=="duck":
            move += ("swim",)
        scope = "week1" if key=="mudling" else "year1"
        pack.add_sheet("creature."+key,name,scope,move,
                       lambda direction,action,frame:creature(key,direction,action,frame),
                       {clip:2 if clip=="idle" else 4 for clip in move})


def structure_assets(pack):
    for key,(name,w,h,*_) in BUILDINGS.items():
        _,_,_,_,_,door,_ = BUILDINGS[key]
        scope = "week1" if key in FIRST_BUILDINGS else "year1"
        for state in ("day","lit","closed"):
            suffix = "" if state=="day" else "."+state
            pack.add("building."+key+suffix,name+" "+{"day":"日間","lit":"亮燈","closed":"關門"}[state],
                     "buildings",building(key,state),scope=scope,anchor=(door,h-4),
                     doorway_px=[door,h-4],draw_bounds=[0,0,w,h],state=state)


def landscape_assets(pack):
    for season in SEASONS:
        scope = "week1" if season=="spring" else "year1"
        for kind in GROUND_IDS:
            for variant in range(3):
                key=f"tile.{kind}.{season}.{variant}"
                pack.add(key,kind+" "+season+" "+str(variant),"scenes",tile(kind,season,variant),scope=scope)
        for key in ("banyan","pine","fruit"):
            pack.add(f"tree.{key}.{season}",key+" "+season,"scenes",tree(season,key),scope=scope,anchor=(27,58))
            if season=="spring":
                target=f"tree.{key}.{season}"
                pack.records["tree."+key] = {**pack.records[target],"alias_of":target}
    for key in CROPS:
        for phase in ("seed","sprout","growing","ripe","regrow"):
            if phase=="regrow" and key!="strawberry":
                continue
            pack.add(f"crop.{key}.{phase}",key+" "+phase,"scenes",crop(key,phase),scope="week1",anchor=(16,31))
    first_props = {"rock","weed","damaged_bridge","bridge","shipping_box","sign","lamp","streetlamp","foam","splash",
                   "rain","sparkle","bed","wardrobe","chair","table","rattan_chair","glass_lamp","tablecloth","wood","fibre",
                   "dew","tea","letter","photo","diary","key","train","rescue_car","mailbox","chest","medicine","tonic",
                   "juice","coffee","water_bottle","milk","shrimp","fish_bitterling","fish_silverback","fish_crucian",
                   "fish_carp","fish_bass","fish_mackerel","fish_squid","fish_moon_snapper","bento_teriyaki","bento_dual",
                   "bento_curry","bento_pepper","bento_pork"}
    for key,name in SYMBOLS.items():
        image=draw_special(key)
        pack.add("prop."+key,name,"scenes",image,scope="week1" if key in first_props else "year1",
                 anchor=(image.width//2,image.height-2))
    for key,name in TOOL_ZH.items():
        pack.add("tool."+key,name,"scenes",icon(key),scope="week1",anchor=(16,16))
    for direction in DIRECTIONS:
        pack.add("bank."+direction,direction+" 岸邊","scenes",bank_edge(direction),
                 scope="week1",anchor=(16,29))


def compose(pack, area, *, season="spring", atmosphere="day", states=(), actors=(), player=None):
    width,height=area["size"]
    image=canvas(width*32,height*32)
    layers=area["layers"]
    grounds=[row[:] for row in layers["ground"]]
    objects=[*layers["floor_detail"],*layers["objects"],*layers["overhang"]]
    for name in states:
        patch=area["variants"][name]
        for entry in patch["cells"]:
            x,y=entry["cell"]
            grounds[y][x]=entry["ground"]
        for hidden in patch["hide"]:
            objects=[item for item in objects if not all(item.get(key)==value for key,value in hidden.items())]
        objects.extend(patch["add"])
    for y,row in enumerate(grounds):
        for x,tile_id in enumerate(row):
            variation=(x*13+y*7+x*y)%3
            image.alpha_composite(pack.images[f"tile.{tile_id}.{season}.{variation}"],(x*32,y*32))
    waters={"water","river","sea","deep_water"}
    for y,row in enumerate(grounds):
        for x,tile_id in enumerate(row):
            if tile_id not in waters:
                continue
            for direction,(dx,dy) in zip(DIRECTIONS,((0,1),(-1,0),(1,0),(0,-1)),strict=True):
                nx,ny=x+dx,y+dy
                if 0<=ny<height and 0<=nx<width and grounds[ny][nx] not in waters|{"wood","border"}:
                    image.alpha_composite(pack.images["bank."+direction],(x*32,y*32))
    objects.extend(actors)
    raised_player=None
    if player:
        x,y,sex,action=player
        actor={"asset":f"actor.player_{sex}","cell":[x,y],"layer":"objects","action":action,
               "direction":"south","subframe":2}
        if area["id"]=="week1":
            raised_player=actor
        else:
            objects.append(actor)
    layer_order={"floor_detail":0,"objects":1,"overhang":2}
    # Floor objects under feet; upper layers sort by the y of the feet.
    objects.sort(key=lambda item:(item["layer"]!="floor_detail",item["cell"][1],layer_order[item["layer"]]))
    if raised_player:
        objects.append(raised_player)
    lights=[]
    for item in objects:
        x,y=item["cell"]
        key=item["asset"]
        state=item.get("state")
        if key.startswith("building.") and atmosphere in {"dusk","night","rain_night"} and state!="closed":
            state="lit"
            if not key.endswith("sluice"):
                lights.append((x*32+16,y*32+15))
        art,anchor=pack.object(key,season,item.get("action"),state)
        if item.get("subframe") is not None:
            record=pack.records[key]
            options=record["frames"][item["action"]][item.get("direction","south")]
            sx,sy,w,h=options[item["subframe"]%len(options)]
            art=pack.images[key].crop((sx,sy,sx+w,sy+h))
        if "scale" in item:
            scale=item["scale"]
            art=art.resize(tuple(round(value*scale) for value in art.size),Image.Resampling.NEAREST)
            anchor=tuple(round(value*scale) for value in anchor)
        px,py=x*32+16-anchor[0],y*32+29-anchor[1]
        image.alpha_composite(art,(px,py))
        if key in {"prop.lamp","prop.streetlamp","prop.lantern","prop.glass_lamp"}:
            lights.append((x*32+16,y*32+14))
    if atmosphere in {"dusk","night","rain","rain_night"}:
        shade={"dusk":(66,58,100,49),"night":(32,48,105,121),"rain":(38,63,83,46),
               "rain_night":(37,49,96,126)}[atmosphere]
        image.alpha_composite(canvas(*image.size,shade))
    if atmosphere in {"dusk","night","rain_night"}:
        warm=canvas(*image.size)
        d=ImageDraw.Draw(warm)
        for px,py in lights:
            for size,alpha in ((26,12),(21,22),(16,39),(9,68),(4,100)):
                d.ellipse((px-size,py-size,px+size,py+size),fill=(251,186,104,alpha))
        image.alpha_composite(warm)
    if atmosphere in {"rain","rain_night"}:
        rain=canvas(*image.size)
        d=ImageDraw.Draw(rain)
        for index in range(width*height//2):
            x=(index*73+17)%image.width
            y=(index*97+3)%image.height
            d.line((x,y,x-2,y+7),fill=(184,217,221,120))
            if index%7==0:
                d.arc((x-4,y+9,x+4,y+13),0,155,fill=(186,215,200,118))
        image.alpha_composite(rain)
    return image


def cinemagraph(pack, name, sex, maps):
    w,h=500,200
    im=canvas(w,h,"#568c92")
    d=ImageDraw.Draw(im)
    if name in {"title_harbor","intro_train"}:
        dusk=name=="title_harbor"
        for i in range(h):
            color=(45+i//2,69+i//3,105+i//4) if dusk else (91+i//2,151+i//4,150+i//6)
            d.line((0,i,w,i),fill=color)
        moon=(318,35,351,68)
        d.ellipse(moon,fill="#f3d8a4")
        if dusk:
            d.ellipse((328,31,355,60), fill=(66,82,115))
        d.polygon(((0,97),(74,54),(127,75),(184,57),(246,78),(330,66),(419,86),(500,78),(500,132),(0,132)),
                  fill="#7f8790" if dusk else "#83a396")
        d.polygon(((0,111),(47,88),(111,100),(173,73),(226,101),(307,93),(412,110),(500,101),(500,145),(0,145)),
                  fill="#5d797d" if dusk else "#608a73")
        d.rectangle((0,118,499,200),fill="#4f788b" if dusk else "#8daa69")
        for n in range(50):
            x=(n*43+5)%490
            y=120+(n*69)%76
            d.line((x,y,x+6+n%13,y),fill="#9db5ad" if dusk else "#bfd187")
        if dusk:
            d.polygon(((0,153),(117,138),(217,158),(264,199),(0,199)),fill="#707b65")
            for x in (62,103,148):
                pic=pack.images["building.harbor_shed.lit"].resize((65,49),Image.Resampling.NEAREST)
                im.alpha_composite(pic,(x,113+(x//23)%11))
            for x,y in ((256,160),(338,175),(407,139)):
                im.alpha_composite(pack.images["prop.boat"],(x,y))
            for x,y in ((42,170),(117,175),(207,187)):
                im.alpha_composite(pack.images["prop.streetlamp"],(x,y-26))
            for y in range(121,194,7):
                d.line((322-(y%12),y,350+(y%13),y),fill="#baac84")
        else:
            d.polygon(((0,168),(175,132),(412,138),(500,152),(500,200),(0,200)),fill="#c4a46e")
            for y in range(143,200,8):
                d.line((12,y,496,y+4),fill="#a58b60")
            for x in (171,220,270,321):
                im.alpha_composite(pack.images["prop.train"].resize((60,54),Image.Resampling.NEAREST),(x,104))
            traveler=person("player_"+sex,"east","read",1)
            im.alpha_composite(traveler.resize((68,82),Image.Resampling.NEAREST),(20,105))
            d.rectangle((0,0,499,11),fill="#3d5359")
            d.rectangle((0,194,499,199),fill="#3d5359")
        return im
    if name=="intro_letter" or name=="recap" or name=="autumn_photo":
        d.rectangle((0,0,499,199),fill="#876858")
        for y in range(0,200,10):
            d.line((0,y,499,y),fill="#9c7c61")
        d.rounded_rectangle((118,26,389,178),8,fill="#ead3a4",outline="#574f53",width=3)
        d.rectangle((135,38,373,164),outline="#c2a47a",width=2)
        item="letter" if name=="intro_letter" else "diary" if name=="recap" else "photo"
        im.alpha_composite(pack.images["prop."+item].resize((180,180),Image.Resampling.NEAREST),(165,8))
        for x,y,key in ((39,109,"tea"),(409,43,"key" if item=="letter" else "ticket"),(419,104,"flowers")):
            im.alpha_composite(pack.images["prop."+key].resize((52,52),Image.Resampling.NEAREST),(x,y))
        return im
    if name=="intro_office":
        d.rectangle((0,0,499,199),fill="#586478")
        for x in range(27,490,50):
            d.rectangle((x,17,x+32,94),fill="#79949a",outline="#3d4b64",width=3)
            d.line((x+3,58,x+29,58),fill="#ba997c",width=2)
        d.rectangle((0,100,499,199),fill="#ae9578")
        d.rectangle((75,115,271,143),fill="#8d735b",outline="#453e4a",width=2)
        d.rectangle((288,125,442,153),fill="#846f61",outline="#453e4a",width=2)
        for x,y,key in ((114,108,"letter"),(193,104,"diary"),(310,109,"lamp")):
            im.alpha_composite(pack.images["prop."+key].resize((46,46),Image.Resampling.NEAREST),(x,y))
        for x,y,key in ((130,125,"player_"+sex),(353,130,"coworker")):
            im.alpha_composite(person(key,"south","read",1).resize((61,73),Image.Resampling.NEAREST),(x,y))
        return im
    if name=="intro_parallel":
        office=cinemagraph(pack,"intro_office",sex,maps)
        home=compose(pack,maps["rest_in"],actors=({"asset":"actor.grandma","cell":[3,4],"layer":"objects","action":"tea"},))
        im.alpha_composite(office.crop((0,0,250,200)),(0,0))
        im.alpha_composite(home.crop((0,20,245,220)),(255,0))
        d.rectangle((250,0,254,199),fill="#e1c999")
        return im
    stage_data={
        "intro_station":("station","spring","dusk",(6,4),(9,7,"read"),("mayor",8,7,"hand_key"),()),
        "arrival_rest":("clinic_lane","spring","dusk",(3,3),(10,8,"idle"),("mayor",9,8,"idle"),()),
        "spring_visit":("farm","spring","day",(1,2),(5,7,"water"),("grandma",6,6,"sit"),()),
        "summer_sluice":("waterway","summer","rain",(4,2),(11,8,"idle"),("fisher",13,8,"idle"),("heavy_rain",)),
        "winter_final":("harbor","winter","night",(7,4),(12,9,"sit"),("grandma",10,9,"sit"),("winter_lighting",)),
    }
    area,season,atmosphere,(left,top),(x,y,action),(npc,nx,ny,n_action),states=stage_data[name]
    draw=compose(pack,maps[area],season=season,atmosphere=atmosphere,states=states,
                 actors=({"asset":"actor."+npc,"cell":[nx,ny],"layer":"objects","action":n_action},),
                 player=(x,y,sex,action))
    clip=(left*32,top*32,left*32+w,top*32+h)
    if clip[2]>draw.width:
        clip=(draw.width-w,clip[1],draw.width,clip[3])
    return draw.crop(clip)


def scene_assets(pack,maps):
    for key,(name,scope) in SCENES.items():
        for sex in ("m","f") if key in CUTSCENE_GENDER else ("any",):
            pack.add(f"scene.{key}.{sex}",name,"scenes",cinemagraph(pack,key,"m" if sex=="any" else sex,maps),
                     scope=scope,kind="cutscene",player=sex)
    for season in SEASONS:
        for key in ("farm","plaza","riverside","harbor"):
            states=("bridge_repaired",) if key=="farm" else ()
            actors=(7,9,"f","water") if key=="farm" else None
            locals_={
                "farm":(("creature.chicken",3,12,"idle"),("creature.duck",15,9,"swim")),
                "plaza":(("actor.seed_vendor",7,6,"stock"),("actor.animal_vendor",11,6,"shop"),
                         ("actor.furniture_vendor",15,6,"shop"),("actor.clerk",19,8,"idle")),
                "riverside":(("actor.fisher",10,11,"rod"),),
                "harbor":(("actor.fisher",13,10,"mend_net"),("actor.visitor",8,11,"travel"))
            }
            cast=tuple({"asset":asset,"cell":[x,y],"layer":"objects","action":action}
                       for asset,x,y,action in locals_[key])
            if key=="farm":
                ripe = {"spring":"wheat","summer":"strawberry","autumn":"carrot","winter":"cabbage"}[season]
                cast+=tuple({"asset":f"crop.{ripe}.{'ripe' if (x+y)%3 else 'growing'}",
                             "cell":[x,y],"layer":"floor_detail"}
                            for y in (9,10) for x in (5,6,7,8) if (x,y)!=(7,9))
            pack.add(f"view.{key}.{season}",maps[key]["name"]+" "+season,"scenes",
                     compose(pack,maps[key],season=season,states=states,player=actors,actors=cast),
                     kind="composed_scene")
    cases={
        "week1_start":("week1","spring","dusk",(),(15,9,"f","idle")),
        "week1_rain_night":("week1","spring","rain_night",("bridge_repaired","market_closed"),(12,7,"m","sword")),
        "farm_before_bridge":("farm","spring","day",(),(15,10,"f","idle")),
        "farm_after_bridge":("farm","spring","day",("bridge_repaired",),(18,10,"f","idle")),
        "farm_expanded":("farm","autumn","day",("bridge_repaired","coop_built","barn_built","glasshouse_built"),(12,7,"m","walk")),
        "market_closed":("plaza","spring","rain",("market_closed",),None),
        "town_night_market":("riverside","summer","night",("night_market",),None),
        "harbor_high_tide":("harbor","summer","day",(),None),
        "harbor_low_tide":("harbor","summer","day",("low_tide",),None),
        "port_winter_lighting":("harbor","winter","night",("winter_lighting","port_lamps_built"),None),
        "upstream_heavy_rain":("waterway","summer","rain",("heavy_rain",),None),
        "farmhouse_in":("farmhouse_in","spring","day",("kitchen_renovated",),None),
    }
    for key,(area,season,light,states,player) in cases.items():
        extra=()
        if key=="week1_rain_night":
            extra=({"asset":"creature.mudling","layer":"objects","cell":[14,7],"action":"warning"},)
        if key.startswith("farm_") and key!="farm_expanded":
            extra=tuple({"asset":"crop.wheat.growing","layer":"floor_detail","cell":[x,y]}
                        for y in (9,10) for x in (5,6,7,8))
        pack.add("view."+key,maps[area]["name"]+" "+key,"scenes",
                 compose(pack,maps[area],season=season,atmosphere=light,states=states,actors=extra,player=player),
                 scope="week1" if area=="week1" else "year1",kind="composed_scene")


GUIDE = (
    ("station","田間車站",(110,110)),("farm","農舍與農田",(241,87)),("woods","溪橋、林地",(403,129)),
    ("waterway","上游舊水道",(509,71)),("plaza","中央廣場、67",(243,221)),
    ("clinic_lane","診所、休養小屋",(357,223)),("residential","民宅後巷",(103,239)),
    ("riverside","鎮河、橋下",(488,244)),("estates","鎮長別墅",(233,325)),
    ("harbor","碼頭、防波堤",(525,369)),
)


def guide_map(pack):
    w,h=690,432
    im=canvas(w,h,"#ddd09f")
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((12,12,w-13,h-13),13,fill="#a0aa71",outline="#887c64",width=2)
    for n in range(310):
        x=20+(n*77)%(w-40)
        y=31+(n*51)%(h-56)
        color=("#889961","#b5b984","#798c66")[n%3]
        d.line((x,y,x+3,y+1),fill=color)
    d.polygon(((446,392),(497,343),(574,340),(616,272),(677,254),(677,419),(382,419)),
              fill="#6396a0",outline="#517985")
    river=((508,55),(462,101),(461,145),(461,194),(473,234),(480,286),(508,323),(544,369))
    d.line(river,fill="#527c80",width=22)
    d.line(river,fill="#81a9a0",width=16)
    d.line(river,fill="#a9c3a8",width=3)
    points={key:xy for key,_,xy in GUIDE}
    routes=(
        ("station","farm"),("station","plaza"),("farm","plaza"),("farm","woods"),
        ("woods","waterway"),("woods","riverside"),("plaza","clinic_lane"),("plaza","residential"),
        ("residential","clinic_lane"),("clinic_lane","riverside"),("plaza","estates"),
        ("estates","harbor"),("riverside","harbor"),("waterway","riverside"),
    )
    for src,dest in routes:
        if (src,dest)==("waterway","riverside"):
            continue
        d.line((points[src],points[dest]),fill="#718164",width=7)
        d.line((points[src],points[dest]),fill="#ecd2a0",width=4)
    keys=("station","farmhouse","wu_house","sluice","store_67","clinic","hsu_house","rest_house","villa","harbor_shed")
    chinese_font=Path("C:/Windows/Fonts/msjhbd.ttc")
    name_font=ImageFont.truetype(str(chinese_font),12) if chinese_font.is_file() else None
    markers=[]
    for index,(key,label,(x,y)) in enumerate(GUIDE,1):
        art=pack.images["building."+keys[index-1]]
        art=art.resize((art.width//2,art.height//2),Image.Resampling.NEAREST)
        im.alpha_composite(art,(x-art.width//2,y-art.height))
        d.ellipse((x-9,y-9,x+9,y+9),fill="#365b61",outline="#fff0c2",width=1)
        d.text((x,y-1),str(index),fill="#fff0c2",font=ImageFont.load_default(),anchor="mm")
        if name_font:
            tx,ty=x+12,y+1
            bounds=d.textbbox((tx,ty),label,font=name_font,anchor="lm")
            d.rounded_rectangle((bounds[0]-2,bounds[1]-1,bounds[2]+3,bounds[3]+2),2,
                                fill="#eee1ba",outline="#b0a57b")
            d.text((tx,ty),label,fill="#3d5552",font=name_font,anchor="lm")
        markers.append({"number":index,"map":key,"label":label,"position_px":[x,y]})
    for x,y in ((51,54),(155,45),(316,44),(570,111),(606,196),(52,294),(342,316),(612,339),(304,153),(165,300)):
        art=pack.images["tree.banyan.spring"].resize((28,33),Image.Resampling.NEAREST)
        im.alpha_composite(art,(x,y))
    return im,{"size":[w,h],"markers":markers,"links":[list(route) for route in routes],
              "route_requirements":{"farm:woods":"bridge_repaired","woods:waterway":"summer_open",
                                    "waterway:riverside":"sluice_repaired"},
              "deferred_routes":[["waterway","riverside"]]}


def run(out):
    pack=Pack(out)
    sprite_assets(pack)
    structure_assets(pack)
    landscape_assets(pack)
    maps=world_maps()
    for key,area in maps.items():
        scope="week1" if key=="week1" else "year1"
        save_json(out,f"maps/{key}.json",area)
        pack.add(f"map.{key}",area["name"],"maps",compose(pack,area),scope=scope,
                 data_path=f"maps/{key}.json")
    guide,readable=guide_map(pack)
    save_json(out,"maps/town-guide.json",readable)
    save_json(out,"staging.json",staging_data())
    pack.add("map.town_guide","新月鎮全鎮導覽","maps",guide,data_path="maps/town-guide.json")
    scene_assets(pack,maps)
    counts=Counter(record["family"] for record in pack.records.values() if not record.get("alias_of"))
    manifest={"format":"newmoon.art.v1","tile_px":32,"map_anchor_px":[16,29],"directions":DIRECTIONS,
              "directions_by_delta":{"0,1":"south","-1,0":"west","1,0":"east","0,-1":"north"},
              "player_gender":{"0":"actor.player_m","1":"actor.player_f"},
              "counts":dict(counts),"count_unit":"unique_png_files",
              "id_counts":dict(Counter(record["family"] for record in pack.records.values())),
              "assets":pack.records,"staging":"staging.json",
              "map_list":[{"id":key,"name":area["name"],"path":f"maps/{key}.json",
                           "png":pack.records[f"map.{key}"]["path"],"scope":"week1" if key=="week1" else "year1"}
                          for key,area in maps.items()],
              "first_week":{"map":"week1","origin_native":[32,170],"origin_web":[0,0],"tile_px":32,
                            "legacy_door_behavior":"panel","base_hour":960},
              "terrain_rules":{"water_ids":["water","river","sea","deep_water"],
                               "skip_bank_against":["wood","border"],"bank_ids":["bank."+d for d in DIRECTIONS],
                               "variation_formula":"(13*x+7*y+x*y)%3"}}
    save_json(out,"manifest.json",manifest)
    print("Built",dict(counts),"and",len(maps),"walkable maps")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,default=ROOT/"pack")
    run(parser.parse_args().out)
