"""Regenerates src/faces/worldmap.h from Natural Earth land outlines (public domain).
Usage: python tools/make_worldmap.py ne_110m_land.geojson"""
import json, sys
from pathlib import Path
from PIL import Image, ImageDraw

S = 8  # draw large, then shrink for cleaner coastlines
img = Image.new("L", (200 * S, 100 * S), 0)
draw = ImageDraw.Draw(img)
xy = lambda ring: [((lon + 180) / 360 * 200 * S, (90 - lat) / 180 * 100 * S) for lon, lat, *_ in ring]
for f in json.loads(Path(sys.argv[1]).read_text())["features"]:
    g = f["geometry"]
    for poly in [g["coordinates"]] if g["type"] == "Polygon" else g["coordinates"]:
        draw.polygon(xy(poly[0]), fill=255)
        for hole in poly[1:]:
            draw.polygon(xy(hole), fill=0)
data = img.resize((200, 100), Image.BOX).point(lambda v: 255 if v > 110 else 0).convert("1").tobytes()
assert len(data) == 2500
rows = ",\n".join("  " + ", ".join(f"0x{b:02X}" for b in data[i:i + 16]) for i in range(0, 2500, 16))
out = Path(__file__).parent.parent / "src/faces/worldmap.h"
out.write_text("#pragma once\n#include <Arduino.h>\n// 200x100 land mask, 1 = land. Made by tools/make_worldmap.py from\n"
               f"// Natural Earth 1:110m land (public domain).\nstatic const uint8_t WORLD_MAP[2500] PROGMEM = {{\n{rows}}};\n")
