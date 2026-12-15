"""Compile the accepted pixel pack into C map tables and an offline page."""

import argparse
import base64
import json
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "art-assets" / "pack"
BUILD = ROOT / "build"


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def token(prefix, value):
    return prefix + re.sub(r"[^A-Z0-9]", "_", value.upper())


def coords(pair):
    return "{" + ",".join(map(str, pair)) + "}"


def array(name, kind, values):
    return f"static const {kind} {name}[] = {{\n" + ",\n".join(values or ["{0}"]) + "\n};\n"


def enum(names):
    return "enum { " + ", ".join(names) + " };\n"


def c_tables(maps):
    conditions = sorted({requirement for area in maps for v in area["variants"].values() for requirement in v["requires"]} |
                        {v["requires"] for area in maps for v in area["exits"] + area["interactions"] if "requires" in v})
    actions = sorted({p["action"] for area in maps for p in area["interactions"]})
    names = [area["id"] for area in maps]
    cond = lambda key: token("COND_", key) if key else "COND_ALWAYS"
    ground = {"water": "CREEK", "river": "RIVER", "deep_water": "RIVER", "sea": "SEA",
              "soil": "TILLED", "field": "FIELD", "border": "BORDER", "wall": "BORDER"}
    data = ["/* Generated from art-assets/pack map JSON. */\n",
            enum([token("AREA_", n) for n in names] + ["AREA_COUNT"]),
            enum(["COND_ALWAYS"] + [cond(x) for x in conditions] + ["COND_COUNT"]),
            enum([token("ACT_", a) for a in actions])]
    area_defs = []
    for area in maps:
        name = area["id"]
        w, h = area["size"]
        layers = area["layers"]
        objects = {(x, y): row["asset"] for layer in ("overhang", "objects") for row in layers[layer] for x, y in [row["cell"]]}
        cells = []
        for y, row in enumerate(layers["ground"]):
            values = []
            for x, value in enumerate(row):
                asset = objects.get((x, y), "")
                logical = ground.get(value, "GRASS")
                if asset.startswith("tree."):
                    logical = "TREE"
                elif asset == "prop.rock":
                    logical = "ROCK"
                elif asset in ("prop.weed", "prop.reeds") and not area["collision"][y][x]:
                    logical = "WEEDS"
                values += [f"{{{logical},{area['collision'][y][x]}}}"]
            cells += [",".join(values)]
        data += [array(name + "_cells", "BaseCell", cells)]
        exits = []
        for e in area["exits"]:
            dx, dy = {"south": (0,1), "north": (0,-1), "east": (1,0), "west": (-1,0)}[e["facing"]]
            exits += [f"{{{coords(e['cell'])},{coords(e['spawn'])},{{{dx},{dy}}},AREA_{e['to'].upper()},{cond(e.get('requires'))},{int(e['kind']=='door')}}}"]
        data += [array(name + "_exits", "WorldExit", exits)]
        points = []
        for p in area["interactions"]:
            approach = p["approach"]
            if len(approach) > 8:
                raise ValueError(f"Approach capacity exceeded at {name}/{p['id']}")
            actor = {"mudling": 1, "reedshade": 2, "bubblecrab": 3}.get(p.get("actor"), 0)
            minutes = p.get("minutes", [p.get("from_minute", 0),0])
            points += ["{" + ",".join((coords(p["target"]), "{" + ",".join(map(coords, approach)) + "}", str(len(approach)),
                                        token("ACT_", p["action"]), cond(p.get("requires")), str(actor),
                                        str(minutes[0]), str(minutes[1]))) + "}"]
        data += [array(name + "_points", "WorldPoint", points)]
        changes = []
        for variant in area["variants"].values():
            keys = variant["requires"]
            if len(keys) != 1:
                raise ValueError(f"Expected one state for a collision variant in {name}")
            for change in variant["cells"]:
                tile = ground.get(change.get("ground"), "GRASS")
                changes += [f"{{{coords(change['cell'])},{cond(keys[0])},{tile},{change['collision']}}}"]
        data += [array(name + "_changes", "WorldChange", changes)]
        area_defs += [f"{{{w},{h},{int(area['indoor'])},{name}_cells,{name}_exits,{len(exits)},{name}_points,{len(points)},{name}_changes,{len(changes)}}}"]
    data += [array("world_maps", "WorldMap", area_defs)]
    return "".join(data), {name: i for i, name in enumerate([""] + conditions)}


def load_pack():
    manifest = read(PACK / "manifest.json")
    maps = [read(PACK / entry["path"]) for entry in manifest["map_list"]]
    if len(maps) != 25 or len({d['id'] for d in maps}) != len(maps):
        raise ValueError("Unexpected walkable map set")
    c_code, conditions = c_tables(maps)
    data = {"manifest": manifest, "maps": maps, "condition": conditions,
            "staging": read(PACK / manifest["staging"]), "guide": read(PACK / "maps" / "town-guide.json")}
    return c_code, data


def bundle(data):
    images = {}
    for entry in data["manifest"]["assets"].values():
        key = entry["path"]
        if key not in images:
            images[key] = base64.b64encode((PACK / key).read_bytes()).decode("ascii")
    data["images"] = images
    compact = json.dumps(data, ensure_ascii=False, separators=(",", ":")).replace("</", "<\\/")
    template = (ROOT / "web" / "template.html").read_text(encoding="utf-8")
    wasm = base64.b64encode((BUILD / "new-moon.wasm").read_bytes()).decode("ascii")
    for marker, content in (("__WASM_BASE64__", wasm),
                            ("/* __PIXEL_RENDERER__ */", (ROOT / "web" / "pixels.js").read_text(encoding="utf-8")),
                            ("/* __YEAR_UI__ */", (ROOT / "web" / "year.js").read_text(encoding="utf-8")),
                            ("__PIXEL_PACK__", compact)):
        if template.count(marker) != 1:
            raise ValueError(f"Expected one bundle marker: {marker}")
        template = template.replace(marker, content)
    output = ROOT / "play.html"
    temporary = output.with_suffix(".tmp")
    temporary.write_text(template, encoding="utf-8", newline="\n")
    temporary.replace(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("phase", choices=["tables", "bundle"])
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    code, data = load_pack()
    if args.phase == "tables":
        (BUILD / "world_data.inc").write_text(code, encoding="utf-8", newline="\n")
    else:
        bundle(data)


if __name__ == "__main__":
    main()
