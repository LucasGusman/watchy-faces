"""Runs before each build. Writes src/version.h from the Git tag, so the watch
can say which version it runs. 3 commits after v1.1.0 becomes 1.1.0-3-gabc1234."""
import subprocess
from pathlib import Path

Import("env")  # PlatformIO provides this
root = Path(env.subst("$PROJECT_DIR"))
try:
    version = subprocess.run(["git", "-C", str(root), "describe", "--tags", "--always", "--dirty"],
                             check=True, capture_output=True, text=True).stdout.strip().removeprefix("v")
except (OSError, subprocess.CalledProcessError):
    version = "unknown"
text = f'#pragma once\n#define FW_VERSION "{version[:40]}"\n'
header = root / "src/version.h"
if not header.exists() or header.read_text() != text:  # unchanged file = no rebuild
    header.write_text(text)
print("Version", version)
