"""Package reproducible Arduino source archives. Never include local firmware, logs or partitions."""

from pathlib import Path
from hashlib import sha256
import re
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
SKETCH = ROOT / "GlassMotion"
OUT = ROOT / "build" / "packages"
ids = [
    int(v)
    for v in re.search(r"ids\[\]=\{(.*?)\}", (SKETCH / "Catalog.h").read_text())[
        1
    ].split(",")
]
headers = [
    "Bloub",
    "BloubData",
    "Catalog",
    "Config",
    "Inputs",
    "Lab",
    "Motion",
    "Particle",
    "Scenes",
    "Skin",
    "Swipe",
    "art",
]
files = ["GlassMotion/GlassMotion.ino"] + ["GlassMotion/" + h + ".h" for h in headers]
notices = ["tools/Bloub-LICENSE.txt", "tools/Bloub-UPSTREAM.txt", "tools/Inter-OFL.txt"]


def package(scene=None):
    key = "all" if scene is None else f"{scene:02d}"
    path = OUT / f"MotionLab-{key}.zip"
    with ZipFile(path, "w") as z:
        for f in (
            files
            + notices
            + ["README.md", "PORTING.md", "tools/build.sh", "gallery.png"]
        ):
            content = (ROOT / f).read_bytes()
            if f.endswith("Config.h") and scene is not None:
                content = content.replace(
                    b"startScene = 88;", f"startScene = {scene};".encode()
                )
                content = content.replace(
                    b"singleScene = false;", b"singleScene = true;"
                )
                assert (
                    f"startScene = {scene};".encode() in content
                    and b"singleScene = true;" in content
                )
            entry = ZipInfo("MotionLab-" + key + "/" + f)
            entry.external_attr = 0o100644 << 16
            z.writestr(entry, content, compress_type=ZIP_DEFLATED, compresslevel=6)
    return sha256(path.read_bytes()).hexdigest() + "  " + path.name + "\n"


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "SHA256SUMS").write_text("".join(package(n) for n in [None] + ids))
