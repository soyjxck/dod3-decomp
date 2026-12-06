"""show.py <address> [asm] [lifted] [callers] : what is known of a function.

Without a word: its line in the inventory (tools/inventory.py makes it), its strings, callers and callees, vtables it is in.
asm     the disassembly, with names for calls and the constants and strings its addresses form
lifted  the lifted C++ body
callers every caller
Any address inside a function will do.
"""
import os
import sqlite3
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402
from ppcimg import Image, scan, opd_table  # noqa: E402

if len(sys.argv) < 2:
    sys.exit(__doc__)
a = int(sys.argv[1], 16)
words = sys.argv[2:]
db = sqlite3.connect("file:%s?mode=ro" % os.path.join(config.DB, "functions.sqlite").replace("\\", "/"), uri=True)
q = lambda s, *p: db.execute(s, p).fetchall()
r = q("select addr,end,size,unit,kind,opd,callers,callees,icalls,name,evidence,module,module_evidence from functions where addr<=? order by addr desc limit 1", a)[0]
f, end = r[0], r[1]
name = dict(q("select addr,name from functions where name is not null"))
print("%08X..%08X  %d bytes, unit %s, %s, %d callers, %d callees, %d indirect calls" % (f, end, r[2], r[3], r[4], r[6], r[7], r[8]))
print("  name: %s   (%s)" % (r[9], r[10]))
print("  module: %s   (%s)" % (r[11], r[12]))
if not words:
    for t, in q("select text from strings where func=? limit 12", f):
        print("  string: %r" % t[:100])
    vt = q("select vtable,slot,class from vtables where func=? limit 400", f)
    if vt:
        print("  in %d vtables: %s" % (len(vt), ", ".join("%08X+%03X %s" % (v, s, c or "") for v, s, c in vt[:8])))
    print("  calls: " + ", ".join("%08X %s" % (c, name.get(c, "")) for c, in q("select distinct callee from calls where caller=?", f)))
    print("  called by: " + ", ".join("%08X %s" % (c, name.get(c, "")) for c, in q("select distinct caller from calls where callee=? limit 25", f)))
if "callers" in words:
    for c, n in q("select distinct caller,(select name from functions where addr=caller) from calls where callee=?", f):
        print("  %08X %s" % (c, n or ""))
if "asm" in words:
    sys.path.insert(0, os.path.join(config.game(), "ps3recomp", "tools"))
    import ppu_disasm
    img = Image()
    opd, rev = opd_table(img)
    note = {}
    for pc, k, v in scan(img, f, end, 0x1981078):
        if k in ("const", "load", "store"):
            s = img.cstr(v) if k == "const" else None
            note[pc] = "%s %08X%s%s" % ("" if k == "const" else k, v, " %r" % s[:50] if s else "",
                                        " -> function %08X %s" % (opd[v][0], name.get(opd[v][0], "")) if v in opd else "")
        elif k in ("call", "tail"):
            note[pc] = name.get(v, "")
    for i in range(f, end, 4):
        w = img.u32(i)
        ins = ppu_disasm.decode(w, i)
        print("%08X  %-9s %-28s %s" % (i, getattr(ins, "mnemonic", ""), getattr(ins, "operands", ""), ("; " + note[i].strip()) if note.get(i) else ""))
if "lifted" in words:
    import lift as L
    print(L.Lift().body("%08X" % f))
