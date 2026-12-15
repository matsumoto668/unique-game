"""Bake an offline asset browser that can be opened directly from disk."""

import json
from pathlib import Path

ART = Path(__file__).resolve().parent.parent


def read(path):
    return json.loads((ART/path).read_text(encoding="utf-8"))


def main():
    pack=read("pack/manifest.json")
    maps={item["id"]:read("pack/"+item["path"]) for item in pack["map_list"]}
    guide=read("pack/maps/town-guide.json")
    data={"assets":pack["assets"],"numbers":pack["counts"],"maps":maps,"guide":guide}
    blob=json.dumps(data,ensure_ascii=False,separators=(",",":")).replace("<","\\u003c")
    template=(ART/"tools/overview-template.html").read_text(encoding="utf-8")
    (ART/"overview.html").write_text(template.replace("__PACK_DATA__",blob),encoding="utf-8")


if __name__=="__main__":
    main()
