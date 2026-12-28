"""Draws all faces on the PC. Usage: .venv\\Scripts\\python tools\\preview\\preview.py
Run `pio run` once first, so the graphics library has been downloaded."""
import subprocess, sys
from pathlib import Path
from PIL import Image

here = Path(__file__).parent
root = here.parent.parent
libs = root / ".pio/libdeps/watchy_v20"
gfx, watchy = libs / "Adafruit GFX Library", libs / "Watchy/src"
gfx = next(p.parent for p in gfx.rglob("Adafruit_GFX.h"))  # its folder moved in version 2
out, build = here / "out", here / "build"
out.mkdir(exist_ok=True)
for old in (*out.glob("*.pbm"), *out.glob("*.png")): old.unlink()
build.mkdir(exist_ok=True)
# Copied on its own, because the Watchy folder also holds device-only headers.
(build / "DSEG7_Classic_Bold_53.h").write_bytes((watchy / "DSEG7_Classic_Bold_53.h").read_bytes())
exe = build / "preview.exe"
subprocess.run([sys.executable, "-m", "ziglang", "c++", "-std=c++17", "-O1", "-w",
                f"-I{here/'shim'}", f"-I{gfx}", f"-I{build}", "-include", "Arduino.h",
                str(here / "preview.cpp"), str(gfx / "Adafruit_GFX.cpp"),
                *map(str, (root / "src/faces").glob("*.cpp")), "-o", str(exe)], check=True)
subprocess.run([str(exe), out.as_posix()], check=True)
scenes = ["midnight", "noon_june", "long_date", "after_launch"]
faces = len(list(out.glob("midnight_light_*.pbm")))
for mode in ("light", "dark"):
    sheet = Image.new("L", (faces * 210 + 10, len(scenes) * 210 + 10), 128)
    for r, s in enumerate(scenes):
        for c in range(faces):
            im = Image.open(out / f"{s}_{mode}_{c}.pbm").convert("L")
            sheet.paste(im, (10 + c * 210, 10 + r * 210))
    sheet.save(out / f"all_{mode}.png")
    print("Wrote", out / f"all_{mode}.png")
