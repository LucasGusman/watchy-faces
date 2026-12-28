"""Tests the saved settings on the PC. Usage: python tools/test/run.py
Run `pio run` once first, so the graphics library has been downloaded."""
import subprocess, sys
from pathlib import Path

here = Path(__file__).parent
root = here.parent.parent
gfx = next((root / ".pio/libdeps/watchy_v20/Adafruit GFX Library").rglob("Adafruit_GFX.h")).parent
shim = root / "tools/preview/shim"
(here / "build").mkdir(exist_ok=True)
exe = here / "build/store_test.exe"
subprocess.run([sys.executable, "-m", "ziglang", "c++", "-std=c++17", "-w", "-DRTC_DATA_ATTR=", f"-I{here/'shim'}",
                f"-I{shim}", f"-I{gfx}", "-include", "Arduino.h", str(here / "store_test.cpp"),
                str(root / "src/store.cpp"), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
