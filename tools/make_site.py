"""Builds site/: the phone page plus the newest v2.0 firmware versions.
Runs on GitHub (pages.yml). The page reads versions.json to offer installs."""
import hashlib, json, shutil, subprocess
from pathlib import Path

KEEP = 5
site = Path("site")
(site / "firmware").mkdir(parents=True)
for file in Path("app").iterdir():
    if file.name not in ("test.mjs", "package.json"):
        shutil.copy(file, site)

releases = json.loads(subprocess.run(
    ["gh", "api", "repos/{owner}/{repo}/releases?per_page=30"], check=True, capture_output=True, text=True).stdout)
releases = [r for r in releases if not r["draft"] and any(a["name"] == "watchy_v20.bin" for a in r["assets"])]
releases.sort(key=lambda r: r["published_at"], reverse=True)
versions = []
for r in releases[:KEEP]:
    tag, file = r["tag_name"], site / "firmware" / f"{r['tag_name']}.bin"
    subprocess.run(["gh", "release", "download", tag, "-p", "watchy_v20.bin", "-O", str(file)], check=True)
    data = file.read_bytes()
    versions.append({"version": tag.removeprefix("v"), "date": r["published_at"][:10], "test": r["prerelease"],
                     "notes": r["body"].strip(), "board": "v20", "file": f"firmware/{file.name}",
                     "size": len(data), "sha256": hashlib.sha256(data).hexdigest()})
(site / "versions.json").write_text(json.dumps(versions, indent=1))
print(*(v["version"] for v in versions))
