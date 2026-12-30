"""Builds app/faces.wasm: the watch's own faces, so the phone page can preview them.
Usage: .venv\\Scripts\\python tools\\web\\build.py   (run `pio run` once first)
Run it after every face change. The page tests compare it with the PC previews."""
import subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent.parent
libs = root / ".pio/libdeps/watchy_v20"
gfx = next(p.parent for p in (libs / "Adafruit GFX Library").rglob("Adafruit_GFX.h"))
build = Path(__file__).parent / "build"
build.mkdir(exist_ok=True)
# Copied on its own, because the Watchy folder also holds device-only headers.
(build / "DSEG7_Classic_Bold_53.h").write_bytes((libs / "Watchy/src/DSEG7_Classic_Bold_53.h").read_bytes())
out = root / "app/faces.wasm"
subprocess.run([sys.executable, "-m", "ziglang", "c++", "-target", "wasm32-wasi", "-mexec-model=reactor",
                "-std=c++17", "-Oz", "-w", "-s", "-fno-exceptions",
                f"-I{root/'tools/preview/shim'}", f"-I{gfx}", f"-I{build}", "-include", "Arduino.h",
                str(root / "tools/web/faces.cpp"), str(gfx / "Adafruit_GFX.cpp"),
                *map(str, sorted((root / "src/faces").glob("*.cpp"))), "-o", str(out)], check=True)
print("Wrote", out, out.stat().st_size, "bytes")
