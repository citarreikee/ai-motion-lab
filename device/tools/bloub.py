"""Build material maps and motion tracks from the four actual ai-motion-lab presets."""

from pathlib import Path
import os, subprocess, shutil, base64, io, json, threading, functools, tempfile
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from PIL import Image

root = Path(__file__).resolve().parents[1]
src = root.parent
(root / "build").mkdir(exist_ok=True)
cache = root / "build/bloub.json"
if not cache.exists():
    with (
        tempfile.TemporaryDirectory() as folder,
        tempfile.TemporaryDirectory() as profile,
    ):
        temp = Path(folder)
        shutil.copytree(src / "vendor/bloub", temp / "vendor/bloub")
        presets = (
            (src / "bloub-shelf.js")
            .read_text()
            .split("const presets=")[1]
            .split(";")[0]
        )
        (temp / "index.html").write_text(
            (root / "tools/bloub.html").read_text().replace("PRESETS", presets)
        )

        class Quiet(SimpleHTTPRequestHandler):
            def log_message(self, *arg):
                pass

        server = ThreadingHTTPServer(
            ("127.0.0.1", 0), functools.partial(Quiet, directory=folder)
        )
        threading.Thread(target=server.serve_forever, daemon=True).start()
        html = subprocess.check_output(
            [
                os.environ.get(
                    "CHROME",
                    shutil.which("chromium")
                    or shutil.which("google-chrome")
                    or "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
                ),
                "--headless",
                "--no-first-run",
                "--disable-background-networking",
                "--use-angle=swiftshader",
                "--enable-unsafe-swiftshader",
                "--user-data-dir=" + profile,
                "--virtual-time-budget=30000",
                "--dump-dom",
                f"http://127.0.0.1:{server.server_port}/",
            ],
            timeout=95,
        ).decode()
        server.shutdown()
        result = html.split("<body>")[1].split("</body>")[0]
        if not result.startswith("["):
            raise RuntimeError(result[:500])
        cache.write_text(result)
items = json.loads(cache.read_text())
assert len(items) == 4 and [a["preset"]["material"] for a in items] == [
    "flat",
    "plush",
    "sticker",
    "matrix",
]
assert [len(a["poses"]) for a in items] == [190, 190, 140, 80]
assert all(
    len(f) == 101 and all(-32768 <= v < 32768 for v in f)
    for a in items
    for f in a["poses"]
)
assert [len(a["tex"]) for a in items] == [0, 1, 4, 1]


def decode(s):
    im = Image.open(io.BytesIO(base64.b64decode(s))).convert("RGBA")
    img = Image.new("RGB", im.size)
    img.paste(im, mask=im.getchannel("A"))
    return img


ref = Image.new("RGB", (4 * 418, 836))
for i, item in enumerate(items):
    im = decode(item["ref"])
    ref.paste(im, (418 * i, 0))
    if i:
        ref.paste(decode(item["tex"][0]), (418 * i, 418))
    print(
        item["preset"],
        item["colors"],
        im.getbbox(),
        len(item["poses"]),
        len(item["poses"][0]),
    )
ref.save(root / "build/ref.png")
for name in ["LICENSE", "UPSTREAM"]:
    shutil.copyfile(src / f"vendor/bloub/{name}.txt", root / f"tools/Bloub-{name}.txt")
with (root / "GlassMotion/BloubData.h").open("w") as f:

    def emit(s):
        print(s, file=f)

    def array(typ, name, values):
        emit("static const " + typ + " " + name + "[]={")
        for j in range(0, len(values), 48):
            emit(",".join(map(str, values[j : j + 48])) + ",")
        emit("};")

    emit(
        "// Generated with Bloub @5e83926 (Jérémy Perret and MeowSora, MIT). See tools/Bloub-LICENSE.txt.\n#pragma once\n#include <stdint.h>\nnamespace bloub {"
    )
    array(
        "int16_t",
        "tracks",
        [v for item in items for frame in item["poses"] for v in frame],
    )
    array("uint16_t", "cloud", [round(r * 12000) for r in items[0]["radii"][::4]])
    for i, item in enumerate(items):
        for j, raw in enumerate(item["tex"]):
            size = [0, 336, 308, 300][i]
            m = 209 - size // 2
            im = decode(raw).crop((m, m, 418 - m, 418 - m))
            q = im.quantize(256, method=Image.Quantize.MEDIANCUT, dither=0)
            colors = q.getpalette()
            colors.extend([0] * (768 - len(colors)))
            clut = [
                ((r & 248) << 8) | ((g & 252) << 3) | (b >> 3)
                for r, g, b in zip(colors[0::3], colors[1::3], colors[2::3])
            ]
            array("uint16_t", f"pal{i}{j}", clut)
            array("uint8_t", f"map{i}{j}", q.tobytes())
    emit("struct Surface{int size; const uint16_t *pal; const uint8_t *map;};")
    emit(
        "static const Surface surfaces[]={{336,pal10,map10},{308,pal20,map20},{308,pal21,map21},{308,pal22,map22},{308,pal23,map23},{300,pal30,map30}};"
    )
    emit("}")
