"""Scene resource bindings for the quests in the first-year design document."""

FIRST_WEEK = (
    ("week1_opening","開場與第一晚","week1","intro_start",("player","mayor","grandma","coworker"),"intro_station"),
    ("week1_visit","探望阿嫲","week1","grandma",("player","grandma"),None),
    ("week1_market","第一次逛市集","week1","seed_stall",("player","seed_vendor","animal_vendor","furniture_vendor"),None),
    ("week1_bridge","橋下卡了木頭","week1","repair_bridge",("player","carpenter"),None),
    ("week1_delivery","跑一趟 67","week1","store_67",("player","seed_vendor","clerk"),None),
    ("week1_fishing","第一竿","week1","fisher",("player","fisher"),None),
    ("week1_memory","寫一件回憶","week1","grandma",("player","grandma"),None),
    ("week1_night","夜裡的泥團","week1","mudling_spawn_1",("player","creature.mudling"),None),
    ("week1_goal","下週想做什麼","week1","farmhouse_door",("player",),"recap"),
)

FIRST_YEAR = (
    ("spring_drawer","抽屜裡的車票","farmhouse_in","diary_ticket",("player","grandma","carpenter"),None),
    ("spring_grandma","我想看看你種的","farm","spring_visit",("player","grandma"),"spring_visit"),
    ("spring_grandma_rain","春末遇雨・農舍喝茶","farmhouse_in","diary_table",("player","grandma"),None),
    ("spring_swap","春苗交換日","plaza","spring_swap",("player","seed_vendor","grandma"),None),
    ("summer_basket","暴雨後的菜籃","riverside","basket_after_rain",("player",),"summer_sluice"),
    ("summer_watergate","找舊水門零件","waterway","old_gate_parts",("player","mayor","fisher"),None),
    ("summer_night_market","河岸晚市","riverside","night_market",("player","clerk","fisher"),None),
    ("autumn_photos","把舊照片帶回市場","plaza","photo_demonstration",
     ("player","seed_vendor","fisher","mayor","grandma_young","fisher_father"),"autumn_photo"),
    ("autumn_project","選一項公共工程","villa_in","public_works",("player","mayor"),None),
    ("autumn_harvest","新月收成宴","plaza","harvest_banquet",("player","seed_vendor","carpenter"),None),
    ("winter_harbor","冬至點燈","harbor","winter_lighting",("player","grandma","mayor","fisher"),"winter_final"),
    ("winter_diary","第一年的最後一行","harbor","finish_year",("player","grandma"),"winter_final"),
    ("after_year","第二年回到農舍","farmhouse_in","diary_table",("player",),None),
    ("lin_tea","兩杯茶","rest_in","tea",("player","doctor","grandma"),None),
    ("lin_garden","後庭那畦菜","clinic_lane","clinic_plot",("player","doctor"),None),
    ("lin_soup","休診時刻","lin_in","garden_soup",("player","doctor"),None),
    ("fisher_first_rod","第一竿","riverside","net_mend",("player","fisher"),None),
    ("fisher_photo","照片裡的碼頭","harbor","fisher_photo",("player","fisher","fisher_father"),None),
    ("fisher_seat","借你坐這裡","riverside","grandma_spot",("player","fisher"),None),
    ("wu_bridge","橋下卡了木頭","farm","bridge_work",("player","carpenter"),None),
    ("wu_wood","留幾塊木頭","woods","woodwork",("player","carpenter"),None),
    ("wu_bench","今天坐誰旁邊","plaza","public_bench",("player","carpenter","seed_vendor"),None),
    ("hsu_market","市場開門了","plaza","seed_stall",("player","seed_vendor"),None),
    ("hsu_letter","還能再比一年","hsu_in","seed_letter",("player","seed_vendor","grandma"),None),
    ("hsu_tasting","留兩顆作種","plaza","compare_berries",("player","seed_vendor"),None),
    ("cheng_delivery","收攤前跑一趟","store_in","delivery",("player","clerk"),None),
    ("cheng_photo","你會拍哪裡","riverside","river_photo",("player","clerk"),None),
    ("cheng_zine","第一期","plaza","zine",("player","clerk"),None),
    ("mayor_keys","鑰匙在這裡","station","platform",("player","mayor"),"intro_station"),
    ("mayor_gate","水門上的字","waterway","old_gate_meeting",("player","mayor","fisher"),None),
    ("mayor_group_photo","前廊的合照","estates","group_photo",
     ("player","mayor","grandma","fisher","doctor","carpenter","seed_vendor","clerk"),None),
    ("parcel","季末包裹與臨時旅客","station","parcel",("player","visitor"),None),
)

SCENE_PROPS = {
    "week1_opening":("letter","key","tea","train","rescue_car","seed_bag"),
    "week1_bridge":("damaged_bridge","bridge","streetlamp","wood","rock"),
    "week1_fishing":("splash",), "week1_night":("dew","sparkle"), "week1_goal":("diary",),
    "spring_drawer":("diary","ticket","table"), "spring_grandma":("chair","diary"),
    "spring_grandma_rain":("tea","diary"), "spring_swap":("seed_bag","harvest_bundle","planter"),
    "summer_basket":("rain","crate"), "summer_watergate":("map_scroll","iron_plate","dew"),
    "summer_night_market":("lantern","fish_dish","juice"),
    "autumn_photos":("photo","letter","photo_book"),"autumn_project":("streetlamp","boardwalk","market_canopy"),
    "autumn_harvest":("festival_food","table","lantern"),"winter_harbor":("diary","lantern","boat"),
    "winter_diary":("diary",),"after_year":("diary","bed"),"lin_tea":("tea",),
    "lin_garden":("planter",),"lin_soup":("soup",),"fisher_photo":("photo","boat"),
    "fisher_seat":("strong_line","bench"),"wu_wood":("wood","workbench"),"wu_bench":("bench",),
    "hsu_letter":("letter","seed_bag"),"hsu_tasting":("strawberry",),"cheng_delivery":("seed_bag","bento_teriyaki"),
    "cheng_photo":("camera",),"cheng_zine":("photo_book",),"mayor_keys":("key",),
    "mayor_gate":("map_scroll","iron_plate"),"mayor_group_photo":("camera","photo"),"parcel":("parcel",),
}

SCHEDULE = (
    ("grandma","rest_in","visit",(3,3),[600,1020],"春季休養，冬季返鎮依劇情安排"),
    ("doctor","clinic_in","supplies",(7,4),[540,1020],"門診"),
    ("fisher","harbor","pier_fish",(18,10),[360,660],"清晨碼頭"),
    ("fisher","riverside","net_mend",(10,11),[720,1020],"午後鎮河"),
    ("carpenter","woods","woodwork",(14,12),[480,720],"上午工作"),
    ("carpenter","farm","bridge_work",(15,10),[720,960],"橋頭任務"),
    ("seed_vendor","plaza","seed_stall",(7,6),[540,960],"開市日"),
    ("seed_vendor","residential","sort_seeds",(6,8),[540,960],"休市日"),
    ("clerk","riverside","river_photo",(9,9),[660,900],"白天拍照"),
    ("clerk","store_in","checkout",(7,5),[960,1380],"晚班"),
    ("mayor","plaza","notices",(10,10),[480,720],"早上巡市場"),
    ("mayor","villa_in","public_works",(7,4),[780,1020],"下午處理鎮務"),
    ("animal_vendor","plaza","animal_stall",(11,6),[540,960],"開市日"),
    ("furniture_vendor","plaza","furniture_stall",(15,6),[540,960],"家具日"),
    ("visitor","station","visitor",(12,9),[540,1020],"臨時來訪"),
)

EVENT_RULES = {
    "spring_grandma":{"season":"spring","rule":"last_week_first_clear_day"},
    "spring_grandma_rain":{"season":"spring","rule":"last_week_all_rain"},
    "spring_swap":{"season":"spring","day":21,"variant":"spring_swap"},
    "summer_basket":{"season":"summer","rule":"after_heavy_rain"},
    "summer_watergate":{"season":"summer","rule":"sluice_quest"},
    "summer_night_market":{"season":"summer","day":20,"variant":"night_market"},
    "autumn_photos":{"season":"autumn","rule":"grandma_photo_received"},
    "autumn_harvest":{"season":"autumn","day":22,"variant":"harvest_banquet"},
    "winter_harbor":{"season":"winter","day":22,"variant":"winter_lighting"},
    "winter_diary":{"season":"winter","day":22,"rule":"after_lighting"},
}


def data():
    events=[]
    for scope,scenes in (("week1",FIRST_WEEK),("year1",FIRST_YEAR)):
        for key,name,map_id,point,cast,still in scenes:
            actors=[]
            for actor in cast:
                if actor=="player":
                    actors.append({"gender_variants":["actor.player_m","actor.player_f"]})
                elif "." in actor:
                    actors.append({"asset":actor})
                else:
                    actors.append({"asset":"actor."+actor})
            props=[]
            for prop in SCENE_PROPS.get(key,()):
                props.append("crop.strawberry.ripe" if prop=="strawberry" else "prop."+prop)
            record={"id":key,"name":name,"scope":scope,"map":map_id,"point":point,"actors":actors,"props":props}
            if still:
                group=["m","f"] if still in {"intro_office","intro_parallel","intro_train","intro_station",
                                             "arrival_rest","spring_visit","winter_final"} else ["any"]
                record["stills"]=[f"scene.{still}.{sex}" for sex in group]
            record.update(EVENT_RULES.get(key,{}))
            events.append(record)
    schedules=[{"actor":"actor."+actor,"map":map_id,"point":point,"at":xy,"minutes":hours,"condition":tag}
               for actor,map_id,point,xy,hours,tag in SCHEDULE]
    return {"format":"newmoon.staging.v1","events":events,"npc_placements":schedules,
            "rules_authority":"game/design","event_count":len(events)}
