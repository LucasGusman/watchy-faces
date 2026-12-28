"""Saves the watch's whole 4 MB of flash, twice, and checks that both copies match.
Usage: .venv\\Scripts\\python tools\\backup.py COM7
The file can contain your Wi-Fi password. Keep it private; Git ignores backup/."""
import subprocess, sys, time
from pathlib import Path

if len(sys.argv) != 2:
    sys.exit(__doc__)
folder = Path(__file__).parent.parent / "backup"
folder.mkdir(exist_ok=True)
stamp = time.strftime("%Y%m%d-%H%M%S")
files = [folder / f"watchy-{stamp}-{n}.bin" for n in "ab"]
for f in files:
    subprocess.run([sys.executable, "-m", "esptool", "--port", sys.argv[1], "--baud", "460800",
                    "read-flash", "0", "0x400000", str(f)], check=True)
a, b = (f.read_bytes() for f in files)
if len(a) != 0x400000 or a != b:
    sys.exit("The two copies differ. Do NOT flash yet. Try another cable, then run this again.")
if a.count(0xFF) == len(a) or a[0x1000] != 0xE9:
    sys.exit("This does not look like a working ESP32 image. Do NOT flash yet.")
files[1].unlink()
print("Backup is good:", files[0])
