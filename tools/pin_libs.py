"""Runs before each build. The Watchy library asks for the newest copy of these
three libraries; this puts them back on the versions we tested."""
import subprocess
from pathlib import Path

PINS = {
    "GxEPD2": "de82887e77a78528ea386e68bba2cb0291d2c319",
    "WiFiManager": "4131fe617d01d746677e8b909379597162c2ca58",
    "Rtc_Pcf8563": "e83b7352c82e9fbcfc93c32c9877353a2e89f65f",
}


def pin(libdeps):
    for name, commit in PINS.items():
        def git(*args):
            return subprocess.run(["git", "-C", str(Path(libdeps) / name), *args],
                                  check=True, capture_output=True, text=True).stdout.strip()
        if git("rev-parse", "HEAD") != commit:
            git("fetch", "--depth", "1", "origin", commit)
            git("checkout", "--force", "--detach", commit)
            print(f"Pinned {name} to {commit[:7]}")


try:
    Import("env")  # PlatformIO provides this
except NameError:
    pass
else:
    pin(env.subst("$PROJECT_LIBDEPS_DIR/$PIOENV"))
