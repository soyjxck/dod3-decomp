"""reach.py <address> <function>[,<function>...] <file.rec> [...]: which labels of these lifted functions do the files reach?

Uses the replay build of <address> (its lifted.obj, case.obj, fn.obj), with a replay program that prints every label passed.
A label's line is where a branch goes; the first instruction of a function counts as one too.
"""
import json
import os
import re
import subprocess
import sys

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, TOOLS)
import config  # noqa: E402
import lift as L  # noqa: E402

TRY, GAME, CLANG = config.TRY, config.game(), config.CLANG
FLAGS = ("/nologo /DWIN32 /D_WINDOWS /EHsc /O2 /Ob2 /DNDEBUG /DWIN32_LEAN_AND_MEAN -std:c++20 -MD -w -fno-strict-aliasing -msse4.1 "
         "/Zc:tlsGuards- -march=x86-64-v3 /clang:-ffp-contract=off /clang:-fno-math-errno /DDOD3_EBOOT=101").split()
INC = ["-I" + os.path.join(GAME, "src"), "-I" + os.path.join(L.ROOT, "src"), "-I" + L.PRISTINE,
       "-I" + os.path.join(GAME, "ps3recomp", "runtime", "ppu"), "-I" + os.path.join(GAME, "ps3recomp", "include")]
a = sys.argv[1].upper().zfill(8)
fns = [x.upper().zfill(8) for x in sys.argv[2].split(",")]
d = os.path.join(TRY, a)
src = open(os.path.join(TOOLS, "replay", "replay.cpp")).read()
src = src.replace('    const bool tells = told', '    if (bench == 0) for (auto& r : s_reached) printf("reached %08X %d\\n", r.first, r.second);\n    const bool tells = told')
p = os.path.join(d, "reach.cpp")
open(p, "w", newline="\n").write(src)
env = json.load(open(os.path.join(TRY, "env.json")))
obj, exe = os.path.join(d, "reach.obj"), os.path.join(d, "reach.exe")
for cmd in ([CLANG] + FLAGS + INC + ["-c", p, "-Fo" + obj],
            [CLANG, "/nologo", "-MD", "-fuse-ld=lld"] + [os.path.join(d, x) for x in ("lifted.obj", "case.obj", "fn.obj")] + [obj, "-Fe" + exe, "/link", "/STACK:16777216"]):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode:
        sys.exit((r.stdout + r.stderr)[:1500])
reached = {}
for f in sys.argv[3:]:
    r = subprocess.run([exe, f, "--fuzz", "0", "--bench", "0"], capture_output=True, text=True)
    for x, n in re.findall(r"^reached ([0-9A-F]{8}) (\d+)", r.stdout, re.M):
        reached[x] = reached.get(x, 0) + int(n)
    print("%s: %s" % (os.path.basename(f), " ".join(l for l in r.stdout.splitlines() if l.startswith("same:"))))
lf = L.Lift()
for f in fns:
    labels = re.findall(r"^loc_([0-9A-F]{8}):", lf.body(f), re.M)
    never = [x[2:] for x in labels if x not in reached]
    print("%s: run %s times, %d of %d labels%s" % (f, reached.get(f, 0), len(labels) - len(never), len(labels), "; never: " + " ".join(never) if never else ""))
