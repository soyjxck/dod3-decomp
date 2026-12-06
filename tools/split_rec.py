"""split_rec.py <all.rec> <game.log>: one <address>.rec per function in $D3_REC, and $D3_DB/recordings.tsv.

recordings.tsv: address, calls recorded, paths, kilobytes, calls a second in the run, calls the recorder gave up on,
why (the last reason).
"""
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402

REC = config.REC
os.makedirs(REC, exist_ok=True)
H = struct.Struct("<IIIIIIIIQ")
n, size, sigs = collections.Counter(), collections.Counter(), collections.defaultdict(set)
out = {}
parts = collections.defaultdict(list)
with open(sys.argv[1], "rb") as f:
    while True:
        h = f.read(H.size)
        if len(h) < H.size:
            break
        magic, total, addr, ret, csr, nr, nw, cs, sig = H.unpack(h)
        if magic != 0x32523344:
            sys.exit("a bad record after %d calls" % sum(n.values()))
        body = f.read(total - H.size)
        if len(body) < total - H.size:
            break
        parts[addr].append(h + body)
        n[addr] += 1
        size[addr] += total
        sigs[addr].add(sig)
for addr, l in parts.items():
    with open(os.path.join(REC, "%08X.rec" % addr), "wb") as f:
        f.writelines(l)
info = {}
for line in open(sys.argv[2], encoding="latin-1"):
    m = re.match(r"\[decomp\] ([0-9A-F]{8}) \S+: (\d+) calls/s; recorded \d+ of (\d+) tried, \d+ paths, [\d.]+ KB(?:, (\d+) given up \(last: (.*)\))?", line)
    if m:
        info[int(m.group(1), 16)] = (m.group(2), m.group(3), m.group(4) or "0", m.group(5) or "")
os.makedirs(config.DB, exist_ok=True)
with open(os.path.join(config.DB, "recordings.tsv"), "w", newline="\n") as f:
    for a in sorted(set(n) | set(info)):
        r = info.get(a, ("?", "?", "0", ""))
        f.write("%08X\t%d\t%d\t%d\t%s\t%s\t%s\t%s\n" % (a, n[a], len(sigs[a]), size[a] // 1024, r[0], r[1], r[2], r[3]))
print("%d functions, %d calls, %.1f MB in %s" % (len(n), sum(n.values()), sum(size.values()) / 1e6, REC))
