"""Extract lab ordering, periods and particle equations from the pinned Motion Lab."""

from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
s = (root.parent / "index.html").read_text()


def section(a, b):
    return s.split(a, 1)[1].split(b, 1)[0]


def records(fragment):
    return [
        (t, e, float(p))
        for t, e, p in re.findall(
            r'title:"([^"]+)",en:"([^"]+)".*?period:([\d.]+)', fragment
        )
    ]


base = records(section("const effects=[", "];"))
particles = records(section("const particleModes = [", "];"))
pres = [
    (t, e, 10.4)
    for t, e in re.findall(
        r'title:"([^"]+)",en:"([^"]+)"', section("const presenceStudies=[", "];")
    )
]
assert len(base) == 2 and len(particles) == 11 and len(pres) == 1
ids = list(range(14)) + [41, 88, 89, 90, 91]
items = [("玻璃光环", "Glass Motion", 23.146)] + base[:1] + particles + pres + base[1:]
periods = [round(p * 1000) for _, _, p in items] + [7600, 7600, 5600, 3200]
f = (root / "GlassMotion/Catalog.h").open("w", encoding="utf-8")


def emit(s):
    print(s, file=f)


emit("#pragma once\n#include <stdint.h>\nnamespace lab {")
emit("constexpr int ids[]={" + ",".join(map(str, ids)) + "};")
emit("constexpr int pages=sizeof(ids)/sizeof(ids[0]);")
emit(
    "constexpr int indexOf(int id){for(int i=0;i<pages;i++)if(ids[i]==id)return i;return -1;}"
)
emit("inline int step(int id,int d){return ids[(indexOf(id)+d+pages)%pages];}")
emit("constexpr uint16_t period[]={" + ",".join(str(v) for v in periods) + "};")
import math

emit(
    "static const uint16_t seeds[]={"
    + ",".join(
        str(int((math.sin(i * 12.9898 + 78.233) * 43758.5453 % 1) * 65536))
        for i in range(1710)
    )
    + "};"
)
emit("}")
f.close()
# Port the 11 deterministic deformations, retaining the upstream geometry.
src = section("   // Inertial tangential flow", "   const pos=rot(")
src = src[src.index("   let theta=") :]
src = re.sub(r"\b(let|const)\b", "float", src)
src = (
    src.replace("===", "==")
    .replace("P.v", "v")
    .replace("Math.PI", "PI")
    .replace("Math.", "")
    .replace("mini?5:6", "6")
    .replace("a0+b*.0", "a0")
)
src = (
    src.replace("pow=2+8*face", "power=2+8*face")
    .replace(",pow)", ",power)")
    .replace("1/pow", "1/power")
)
for key, repl in {
    "sin": "sn",
    "cos": "cs",
    "max": "fmaxf",
    "min": "fminf",
    "abs": "fabsf",
    "pow": "powf",
    "log": "logf",
    "floor": "floorf",
    "sqrt": "sqrtf",
    "lerp": "lerp1",
    "clamp": "clip",
    "cycleGate": "gate",
}.items():
    src = re.sub(r"\b" + key + r"\(", repl + "(", src)
src = re.sub(r"(?<![a-zA-Z0-9_])(\d*\.\d+|\d+\.)(?![\w.])", r"\1f", src)
src = re.sub(r"     float d1=fmaxf.*", "", src)
src = src.replace("PI", "pi")
src = src.replace(
    "float s=i%2==0?-1:1, count=n/2, j=floorf(i/2)",
    "float s=i%2==0?-1:1, count=n/2, j=i/2",
)
assert all(f"if(kind=={k})" in src for k in range(11))
(root / "GlassMotion/Particle.h").write_text(
    "// Adapted from citarreikee/ai-motion-lab index.html, particleStudy, 6e5a44a.\n"
    + src
)

import shutil, subprocess

if shutil.which("clang-format"):
    subprocess.run(
        ["clang-format", "-i", str(root / "GlassMotion/Particle.h")], check=True
    )
