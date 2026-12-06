"""fill.py <address> <file.rec> [rounds]: makes a file of made calls runnable.

Runs the replay program of the address (try.py must have built it once) on the file. Memory the lifted body reads and the
file does not have is added to every call: from the executable's image, else zeros. Functions it misses are added to
also.txt and the program is built again. Stops when nothing is missing any more.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import config  # noqa: E402
import lift as L  # noqa: E402
import rec  # noqa: E402
from ppcimg import Image  # noqa: E402

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TRY = config.TRY
a, path = sys.argv[1].upper().zfill(8), os.path.abspath(sys.argv[2])
rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 60
d = os.path.join(TRY, a)
exe, also = os.path.join(d, a + ".exe"), os.path.join(d, "also.txt")
where = L.Lift().where
img = Image()
for k in range(rounds):
    r = subprocess.run([exe, path, "--fuzz", "0", "--bench", "0"], capture_output=True, text=True)
    reads = {int(x, 16) for x in re.findall(r"lifted: a read of memory that is not recorded, at ([0-9A-F]{8})", r.stdout)}
    known = set(open(also).read().split()) if os.path.exists(also) else set()
    calls = {x for x in re.findall(r"^missing-call ([0-9A-F]{8})", r.stdout, re.M) if x in where and x not in known}
    print("round %d: %d reads, %d functions missing" % (k, len(reads), len(calls)), flush=True)
    if not reads and not calls:
        break
    if calls:
        open(also, "w").write("\n".join(sorted(known | calls)) + "\n")
        q = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "try.py"), a, "--fuzz", "0", "--bench", "1"], capture_output=True, text=True)
        if "PASS" not in q.stdout and "FAIL" not in q.stdout:
            sys.exit(q.stdout[-600:] + q.stderr[-600:])
    if reads:
        cs = rec.load(path)
        for b in reads:
            for x in range(b - 64, b + 128, 16):
                data = img.bytes(x, 16)
                if len(data) != 16:
                    if x != b:
                        continue
                    data = b"\0" * 16
                for c in cs:
                    if x not in c.mem:
                        c.mem[x] = bytearray(data)
        rec.save(path, cs)


# calls the check gives up on are taken out: on real memory nothing would stop them (one filled gigabytes)
def gives_up(cs):
    rec.save(path + ".part", cs)
    q = subprocess.run([exe, path + ".part", "--fuzz", "0", "--bench", "0"], capture_output=True, text=True)
    return not re.search(r"could not be run: 0,", q.stdout)


def good(cs):
    if not cs or not gives_up(cs):
        return cs
    if len(cs) == 1:
        return []
    return good(cs[:len(cs) // 2]) + good(cs[len(cs) // 2:])


cs = rec.load(path)
kept = good(cs)
rec.save(path, kept)
os.remove(path + ".part")
print("%d of %d calls kept" % (len(kept), len(cs)))
r = subprocess.run([exe, path, "--fuzz", "0", "--bench", "0"], capture_output=True, text=True)
print("\n".join(l[:200] for l in r.stdout.splitlines() if not l.startswith("missing")))
