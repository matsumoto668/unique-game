"""Check physical PNGs, animation frames, source parity and traversable connections."""

import argparse
import ast
from collections import Counter, defaultdict, deque
import hashlib
import json
from pathlib import Path
import re

from PIL import Image

from maps import LEGACY_WALK, NEIGHBORS

ART = Path(__file__).resolve().parent.parent
PROJECT = ART.parent
DIRECTIONS = {"south","west","east","north"}
GAME_FILES = {
    "game.c":"fb688dd09cbffb8ba4d04d81c3a72fe93efc9486a78b5f646d02e2337ee9523d",
    "game.h":"b605671d4b170a9a7732443f8102863b502de48f20bf2fe03f1a028f26b32d60",
    "view.c":"e4e385786e775ec7b56a1dfb5df9270115b2ad5c423862ecfdba354fd42b53cd",
    "play.html":"4f6edb97353403b66c641d47bcb1a4349093bc54244c8b79614c7811ac13683c",
    "web/template.html":"49cc7ea083b67a7ef436db3030223fd92290a98a2d62c0b8f77859f9e0501280",
    "web/bridge.c":"2a0ce1ba80ea8e36c90e429119550ccc2104ce3acfabc4cf852acb459ec313ae",
    "main.c":"51109d7aa02c5636cf39b7c4393e48e3dcef36af29477f7c9f766c5a9c5faaba",
    "build-web.ps1":"c88ff1f995df4ced80a0d4a583d93e5724012c722f3139641af4b7f4f064e07f",
    "build.ps1":"0bcc88eaf4548958347e8918cf512c21e96427736c0037ea38d8563096f9ba2c",
    "app.h":"3be36ed6778d8e1be9323e8fc3af554b691acbdc0739f8c27d9dfcf41c2a4f94",
    "content/story.h":"63a4e53f85b0daf511e608f3a3c9aa98a10d43cbd96951304c4d8bb2013be155",
}


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def need(condition, message):
    if not condition:
        raise ValueError(message)


def inspect_pngs(root, manifest):
    records=manifest["assets"]
    paths=defaultdict(list)
    counts=Counter()
    sprites=Counter()
    for asset_id,record in records.items():
        need(re.fullmatch(r"[a-z][a-z0-9_.]*",asset_id),asset_id)
        path=root/record["path"]
        need(path.is_relative_to(root) and ".." not in Path(record["path"]).parts,asset_id)
        need(path.is_file(),f"{asset_id}: missing {path}")
        paths[record["path"]].append(asset_id)
        alias=record.get("alias_of")
        if alias:
            target=records.get(alias,{})
            need(target.get("path")==record["path"] and not target.get("alias_of"),f"{asset_id}: invalid alias")
            need(record["size"]==target["size"],f"{asset_id}: alias size")
            continue
        counts[record["family"]]+=1
        with Image.open(path) as art:
            art.load()
            need(art.format=="PNG" and art.mode=="RGBA",f"{asset_id}: expected RGBA PNG")
            need(list(art.size)==record["size"],f"{asset_id}: {art.size} vs. {record['size']}")
            alpha=art.getchannel("A")
            lo,hi=alpha.getextrema()
            need(hi>0,f"{asset_id}: all transparent")
            if asset_id.startswith(("actor.","portrait.","creature.","crop.","building.","tree.","prop.","bank.","tool.")):
                need(lo==0,f"{asset_id}: needs transparent edges")
            if "anchor" in record:
                x,y=record["anchor"]
                need(0<=x<art.width and 0<=y<art.height,f"{asset_id}: invalid anchor")
            filled_boxes=set()
            for action,directions in record.get("frames",{}).items():
                need(set(directions)==DIRECTIONS,f"{asset_id}.{action}: missing direction")
                need(len({len(items) for items in directions.values()})==1,f"{asset_id}.{action}: unequal frame counts")
                for direction,frames in directions.items():
                    need(len(frames)>=2,f"{asset_id}.{action}.{direction}: no animation")
                    signatures=set()
                    for frame in frames:
                        x,y,w,h=frame
                        need(x>=0 and y>=0 and w>0 and h>0 and x+w<=art.width and y+h<=art.height,
                             f"{asset_id}.{action}.{direction}: out of bounds {frame}")
                        need(tuple(frame) not in filled_boxes,f"{asset_id}: frame rectangle reused")
                        filled_boxes.add(tuple(frame))
                        bbox=(x,y,x+w,y+h)
                        need(alpha.crop(bbox).getbbox() is not None,f"{asset_id}.{action}.{direction}: empty {frame}")
                        signatures.add(art.crop(bbox).tobytes())
                        sprites["frames"]+=1
                    need(len(signatures)>1,f"{asset_id}.{action}.{direction}: identical animation frames")
            sprites["sheets"]+="frames" in record
    for path,ids in paths.items():
        real=[item for item in ids if "alias_of" not in records[item]]
        need(len(real)==1,f"duplicate physical PNG path {path}: {ids}")
        need(all(item==real[0] or records[item]["alias_of"]==real[0] for item in ids),str(ids))
    all_files={path.relative_to(root).as_posix() for path in root.rglob("*.png")}
    need(all_files==set(paths),f"unlisted / missing PNGs: {all_files^set(paths)}")
    need(manifest["count_unit"]=="unique_png_files" and dict(counts)==manifest["counts"],"physical counts")
    need(dict(Counter(r["family"] for r in records.values()))==manifest["id_counts"],"ID counts")
    return {"physical_png":dict(counts),"asset_ids":manifest["id_counts"],**sprites}


def source_grid():
    core=(PROJECT/"game.c").read_text(encoding="utf-8")
    source=core.split("static void make_map",1)[1].split("static void reset_monsters",1)[0]
    header=(PROJECT/"game.h").read_text(encoding="utf-8")
    w,h=map(int,re.search(r"MAP_W\s*=\s*(\d+)\s*,\s*MAP_H\s*=\s*(\d+)",header).groups())
    tile_names=re.search(r"typedef enum \{\s*([\w,\s]+?)\}\s*Tile;",header).group(1)
    tile={word:i for i,word in enumerate(re.findall(r"\w+",tile_names))}
    expressions=[]
    allowed=(ast.Expression,ast.BoolOp,ast.Or,ast.And,ast.Compare,ast.Name,ast.Load,ast.Constant,ast.Eq,
             ast.NotEq,ast.Gt,ast.GtE,ast.Lt,ast.LtE,ast.BinOp,ast.Sub,ast.Add)
    for predicate,name in re.findall(r"(?:if|else if) \((.*)\) tile = (\w+);",source):
        expression=ast.parse(predicate.replace("||"," or ").replace("&&"," and "),mode="eval")
        need(all(isinstance(node,allowed) for node in ast.walk(expression)),f"unsupported C map rule {predicate}")
        need(all(node.id in {"x","y","MAP_W","MAP_H"} for node in ast.walk(expression) if isinstance(node,ast.Name)),
             f"unexpected C map symbol {predicate}")
        expressions.append((compile(expression,"<make_map>","eval"),tile[name]))
    need(len(expressions)==8,"C initial grid branch count changed")
    code={"MAP_W":w,"MAP_H":h,"__builtins__":{}}
    grid=[]
    for y in range(h):
        grid.append([next((value for predicate,value in expressions if eval(predicate,code,{"x":x,"y":y})),
                          tile["GRASS"]) for x in range(w)])
    span=re.search(r"for \(int y = (\d+); y <= (\d+); \+\+y\)\s*"
                   r"for \(int x = (\d+); x <= (\d+); \+\+x\) game->land\[y\]\[x\] = (\w+);",source)
    need(span,"C tilled span changed")
    y0,y1,x0,x1=map(int,span.groups()[:4])
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            grid[y][x]=tile[span.group(5)]
    for key in ("trees","rocks","grasses"):
        array=re.search(rf"const Point {key}\[\] = \{{(.*?)\}};",source).group(1)
        value=re.search(rf"land\[{key}\[i\]\.y\]\[{key}\[i\]\.x\] = (\w+);",source).group(1)
        for x,y in re.findall(r"\{(\d+),(\d+)\}",array):
            grid[int(y)][int(x)]=tile[value]
    for y,x,key in re.findall(r"land\[(\d+)\]\[(\d+)\] = (\w+);",source):
        grid[int(y)][int(x)]=tile[key]
    walking=core.split("static bool walkable",1)[1].split("void game_sleep",1)[0]
    allowed_tiles={tile[name] for name in re.findall(r"tile\s*==\s*(\w+)",walking)}
    need(allowed_tiles==LEGACY_WALK,"C rule for walkable tiles changed")
    return grid,allowed_tiles


def inside(area, cell):
    x,y=cell
    w,h=area["size"]
    return 0<=x<w and 0<=y<h


def open_at(grid, cell):
    x,y=cell
    return 0<=y<len(grid) and 0<=x<len(grid[y]) and grid[y][x]==0


def reach(grid, start):
    need(open_at(grid,start),f"blocked start {start}")
    entered={tuple(start)}
    todo=deque([start])
    while todo:
        x,y=todo.popleft()
        for dx,dy in NEIGHBORS:
            destination=(x+dx,y+dy)
            if destination not in entered and open_at(grid,destination):
                entered.add(destination)
                todo.append(destination)
    return entered


def patched(area, *states):
    grid=[row[:] for row in area["collision"]]
    for flag in states:
        for change in area["variants"][flag]["cells"]:
            x,y=change["cell"]
            grid[y][x]=change["collision"]
    return grid


def validate_maps(root, manifest):
    assets=manifest["assets"]
    areas={item["id"]:read(root/item["path"]) for item in manifest["map_list"]}
    stats=Counter()
    legacy=areas["week1"]
    legacy_grid,allowed_tiles=source_grid()
    need(legacy_grid==legacy["legacy_tile_ids"],"first-week grid differs from make_map in game.c")
    need(legacy["collision"]==[[int(tile not in allowed_tiles) for tile in row] for row in legacy_grid],
         "first-week collision differs")
    original=reach(legacy["collision"],(15,9))
    bridge_open=reach(patched(legacy,"bridge_repaired"),(15,9))
    need((3,3) in original and (11,9) in original,"first-week farmhouse / southern bridge unreachable")
    need((12,7) not in original and (12,7) in bridge_open,"first-week bridge behavior changed")
    need(len(bridge_open)>len(original),"bridge does not open forest")
    need(len(legacy_grid)*len(legacy_grid[0])==416,"first-week tile count changed")
    stats["legacy_c_tiles"]=416
    guide=read(root/assets["map.town_guide"]["data_path"])
    need([marker["number"] for marker in guide["markers"]]==list(range(1,11)),"guide marker numbering")
    for marker in guide["markers"]:
        need(marker["map"] in areas,"guide map ID missing")
        x,y=marker["position_px"]
        need(0<=x<guide["size"][0] and 0<=y<guide["size"][1],"guide marker out of bounds")
    for area in areas.values():
        key=area["id"]
        width,height=area["size"]
        grid=area["collision"]
        layers=area["layers"]
        need(len(grid)==len(layers["ground"])==height and area["tile_px"]==32,key)
        for grow,crow in zip(layers["ground"],grid,strict=True):
            need(len(grow)==len(crow)==width and set(crow)<={0,1},f"{key}: bad row")
            need(all(f"tile.{item}.spring.0" in assets for item in grow),f"{key}: unknown terrain")
        for kind in ("floor_detail","objects","overhang"):
            for item in layers[kind]:
                need(item["layer"]==kind and inside(area,item["cell"]) and item["asset"] in assets,
                     f"{key}: invalid art object {item}")
                if state:=item.get("state"):
                    need(state=="day" or f"{item['asset']}.{state}" in assets,f"{key}: invalid state {item}")
        seen_points=set()
        portal_cells=[tuple(portal["cell"]) for portal in area["exits"]]
        need(len(set(portal_cells))==len(portal_cells),f"{key}: ambiguous exit positions")
        can_reach=set()
        default_start=(15,9) if key=="week1" else tuple(area["exits"][0]["cell"])
        can_reach.update(reach(grid,default_start))
        variants=area["variants"]
        for flag,variant in variants.items():
            stats["map_variants"]+=1
            for item in variant["cells"]:
                need(inside(area,item["cell"]) and item["collision"] in (0,1) and
                     f"tile.{item['ground']}.spring.0" in assets,f"{key}/{flag}: bad tile patch {item}")
            for item in variant["add"]+variant["hide"]:
                need(inside(area,item["cell"]) and item["asset"] in assets,f"{key}/{flag}: bad object patch {item}")
            variant_grid=patched(area,flag)
            can_reach.update(reach(variant_grid,default_start))
            need(all(open_at(variant_grid,cell) for cell in portal_cells),f"{key}/{flag}: blocked portal")
        for portal in area["exits"]:
            destination=areas[portal["to"]]
            authorizing=portal.get("requires")
            source_grid_for_portal=patched(area,authorizing) if authorizing in variants else grid
            target_grid=patched(destination,authorizing) if authorizing in destination["variants"] else destination["collision"]
            need(open_at(source_grid_for_portal,portal["cell"]),f"source portal blocked: {portal}")
            need(open_at(target_grid,portal["spawn"]),f"entrance spawn blocked: {portal}")
            need(tuple(portal["cell"]) in reach(source_grid_for_portal,default_start),
                 f"portal inaccessible in its required state: {portal}")
            returns=[other for other in destination["exits"] if other["to"]==key and other["cell"]==portal["spawn"]]
            need(len(returns)==1 and returns[0]["spawn"]==portal["cell"] and returns[0].get("requires")==authorizing,
                 f"entrance is not a reciprocal pair: {portal}")
            need(len(reach(target_grid,portal["spawn"]))>=2,f"portal spawns on an isolated grid cell: {portal}")
            stats["directed_exits"]+=1
        for point in area["interactions"]:
            need(point["id"] not in seen_points,f"{key}: duplicate point {point['id']}")
            seen_points.add(point["id"])
            need(inside(area,point["target"]),f"{key}: target outside map {point}")
            need(all(inside(area,cell) for cell in point["approach"]),f"{key}: stand outside map {point}")
            need(any(tuple(cell) in can_reach for cell in point["approach"]),f"{key}: no reachable approach {point}")
            if actor:=point.get("actor"):
                need("creature."+actor in assets,f"{key}: creature sprite missing")
            stats["interaction_points"]+=1
        if key!="week1":
            need(len(can_reach)>=18,key)
        stats["walkable_maps"]+=1
    need((18,10) not in reach(areas["farm"]["collision"],(10,18)),"farm bridge can be bypassed before repair")
    need((18,10) in reach(patched(areas["farm"],"bridge_repaired"),(10,18)),"farm bridge cannot be crossed")
    need(not open_at(areas["harbor"]["collision"],(12,13)) and
         open_at(patched(areas["harbor"],"low_tide"),(12,13)),"tide pool collision")
    need(open_at(areas["farm"]["collision"],(15,16)) and
         not open_at(patched(areas["farm"],"heavy_rain"),(15,16)),"flood collision")
    need(all(area["size"][0]*32==assets[f"map.{key}"]["size"][0] and
             area["size"][1]*32==assets[f"map.{key}"]["size"][1] for key,area in areas.items()),"preview scale")
    staging=read(root/manifest["staging"])
    stage_ids=set()
    for event in staging["events"]:
        area=areas[event["map"]]
        need(event["id"] not in stage_ids,event["id"])
        stage_ids.add(event["id"])
        need(event["point"] in {spot["id"] for spot in area["interactions"]},
             f"staging point missing: {event['id']}")
        need(not event.get("variant") or event["variant"] in area["variants"],event["id"])
        need(all(asset in assets for asset in event["props"]+event.get("stills",[])),event["id"])
        for actor in event["actors"]:
            ids=actor.get("gender_variants",[actor.get("asset")])
            need(all("frames" in assets.get(key,{}) for key in ids),f"staging actor missing: {event['id']}")
    need(len(stage_ids)==staging["event_count"],"inconsistent event count")
    for actor in staging["npc_placements"]:
        value=areas[actor["map"]]
        need(actor["actor"] in assets and open_at(value["collision"],actor["at"]),f"NPC placement invalid: {actor}")
        need(actor["point"] in {spot["id"] for spot in value["interactions"]},f"NPC point invalid: {actor}")
    stats["staged_events"]=len(stage_ids)
    stats["npc_placements"]=len(staging["npc_placements"])
    return dict(stats)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack",type=Path,default=ART/"pack")
    parser.add_argument("--write-report",action="store_true")
    parser.add_argument("--check-source-snapshot",action="store_true")
    args=parser.parse_args()
    manifest=read(args.pack/"manifest.json")
    report={**inspect_pngs(args.pack,manifest),**validate_maps(args.pack,manifest)}
    changed=[name for name,digest in GAME_FILES.items()
             if hashlib.sha256((PROJECT/name).read_bytes()).hexdigest()!=digest]
    report["original_files_matching_snapshot"]=len(GAME_FILES)-len(changed)
    report["source_changed_since_snapshot"]=changed
    if args.check_source_snapshot:
        need(not changed,f"Existing game file changed since the asset audit: {', '.join(changed)}")
    if args.write_report:
        path=ART/"verification.json"
        path.write_text(json.dumps(report,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,ensure_ascii=False))


if __name__=="__main__":
    main()
