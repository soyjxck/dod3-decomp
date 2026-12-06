"""inventory.py: the function inventory of the executable, as $D3_DB/functions.sqlite and $D3_DB/functions.tsv.

  functions  address, end, size, lifted unit, kind, OPD, caller and callee counts, indirect calls, name, the name's
             evidence, module and the module's evidence
  calls      caller, callee, how (call, tail, bc)
  refs       function, address constant (strings, vtables, data)
  strings    function, the string it refers to
  vtables    vtable address, slot, function, class
  classes    class name, its constructor, vtable, object size, parent

Names come only from what the executable shows: UnrealScript native tables ("UActorexecTrace" next to a function
pointer), the engine's class registration (a class's wide-character name next to its constructor, whose vtable store
gives the vtable), import stubs, and functions the port already names (src/cpu/eboot.h). Everything else keeps its
address. Run: python -I tools/inventory.py (D3_GAME, D3_LIFT; D3_ELF and D3_ANALYSIS if not in their default
places: tools/config.py). About 15 s.
"""
import bisect
import collections
import json
import os
import re
import sqlite3
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402
from ppcimg import *  # noqa: E402,F403

t0 = time.time()
img = Image()
opd, rev = opd_table(img)
lift = lift_functions()
fj = load_functions_json()
os.makedirs(DB, exist_ok=True)
imports = json.load(open(os.path.join(config.analysis(), "EBOOT_101.imports.json")))
stub_name = {int(i["stub"], 16): "%s.%s" % (i["library"], i.get("name") or i["nid"]) for i in imports}
try:
    sys.path.insert(0, os.path.join(config.game(), "ps3recomp", "tools"))
    import nid_database
    nd = None
    for k in dir(nid_database):
        v = getattr(nid_database, k)
        if isinstance(v, dict) and len(v) > 500:
            nd = v
            break
    if nd:
        for i in imports:
            n = nd.get(int(i["nid"], 16))
            if n:
                stub_name[int(i["stub"], 16)] = "%s.%s" % (i["library"], n if isinstance(n, str) else n[-1])
except Exception as ex:
    print("no NID names:", ex)

# ---- the functions: every OPD entry, every bl target, every definition of the lift that is not a tail entry
starts = set(rev)
toc_of = {c: opd[a[0]][1] for c, a in rev.items()}
bl = set()
for pc in range(TEXT_LO, TEXT_HI, 4):
    w = img.u32(pc) if False else None
    break
data = img.d
base = img.off(TEXT_LO)
words = memoryview(data)[base:base + (TEXT_HI - TEXT_LO)]
import array
arr = array.array("I", bytes(words))
arr.byteswap()
for i, w in enumerate(arr):
    if w >> 26 == 18 and w & 3 == 1:
        li = w & 0x3fffffc
        if li & 0x2000000:
            li -= 0x4000000
        t = TEXT_LO + i * 4 + li
        if TEXT_LO <= t < TEXT_HI:
            bl.add(t)
starts |= bl
# a lift definition that follows the end of another function (blr, b, bctr, nop/zero padding) and starts like one
def ends_flow(w):
    return w in (0x4e800020, 0x4e800420, 0, 0x60000000) or (w >> 26 == 18 and not w & 1)
kinds = {}
for a in lift:
    if a in rev:
        kinds[a] = "opd"
    elif a in bl:
        kinds[a] = "bl"
    else:
        i = (a - TEXT_LO) // 4
        kinds[a] = "other" if i and ends_flow(arr[i - 1]) else "tail"
for a in starts:
    kinds.setdefault(a, "opd" if a in rev else "bl")
funcs = sorted(a for a, k in kinds.items() if k != "tail" and a < 0x157c4e0)
# padding the lift took for an entry: nothing calls it and the real function starts within 16 bytes
funcs = [a for i, a in enumerate(funcs) if not (kinds[a] == "other" and i + 1 < len(funcs) and funcs[i + 1] - a <= 16)]
tails = sorted(a for a, k in kinds.items() if k == "tail")
end_of = {}
for i, a in enumerate(funcs):
    end_of[a] = funcs[i + 1] if i + 1 < len(funcs) else 0x157c4bc
print("%d functions (%d with a descriptor, %d only called, %d other), %d tail entries; %.0f s" % (
    len(funcs), sum(kinds[a] == "opd" for a in funcs), sum(kinds[a] == "bl" for a in funcs),
    sum(kinds[a] == "other" for a in funcs), len(tails), time.time() - t0))

fset = set(funcs)


def func_at(a):
    i = bisect.bisect_right(funcs, a) - 1
    return funcs[i] if i >= 0 and a < end_of[funcs[i]] else None


# ---- one pass over each
calls, refs, icalls, syscalls, vstores = [], [], collections.Counter(), collections.Counter(), {}
consts = collections.defaultdict(set)
for a in funcs:
    for pc, kind, v in scan(img, a, end_of[a], toc_of.get(a) or 0x1981078):
        if kind in ("call", "tail", "bc"):
            calls.append((a, v, kind))
        elif kind == "const":
            consts[a].add(v)
        elif kind in ("load", "store"):
            refs.append((a, v, kind))
        elif kind == "icall":
            icalls[a] += 1
        elif kind == "syscall":
            syscalls[a] += 1
        elif kind == "vstore":
            vstores.setdefault(a, []).append((pc,) + v)
print("scanned; %.0f s" % (time.time() - t0))

# ---- vtables: runs of descriptor addresses in read-only data, split where code forms an address into a run
all_consts = set()
for s in consts.values():
    all_consts |= s
runs = []
a = 0x1580400
while a < 0x1787400:
    if img.u32(a) in opd:
        b = a
        while img.u32(b) in opd:
            b += 4
        runs.append((a, b))
        a = b
    else:
        a += 4
vt = {}
for lo, hi in runs:
    heads = sorted({lo} | {x for x in all_consts if lo <= x < hi and not x & 3}) if hi - lo >= 8 or lo in all_consts else []
    for i, h in enumerate(heads):
        e = heads[i + 1] if i + 1 < len(heads) else hi
        # a vtable's own base is what code stores; it may be longer than the next head when code only points inside
        vt[h] = [opd[img.u32(x)][0] for x in range(h, e, 4)]
print("%d runs of function pointers, %d tables" % (len(runs), len(vt)))

name, why = {}, {}


def give(a, n, e):
    if a in fset and a not in name:
        name[a], why[a] = n, e


# ---- 1. what the port already names
for line in open(os.path.join(config.game(), "src", "cpu", "eboot.h")):
    if line.startswith("#else"):
        break
    m = re.match(r"#define DOD3_FN_(\w+)\s+func_([0-9A-F]{8})\s*(?:/\* (.*?) ?(?:\(|\*/))?", line)
    if m and "_LIFTED" not in m.group(1):
        give(int(m.group(2), 16), (m.group(3) or "").strip() or m.group(1), "port: src/cpu/eboot.h")

# ---- 2. UnrealScript natives: {char* "ClassexecName", descriptor}
natives = []
ptr_lo, ptr_hi = 0x1787480, 0x197ff80
o = img.off(ptr_lo)
for a in range(ptr_lo, RW_HI - 8, 4):
    p = img.u32(a)
    if p and 0x1580000 <= p < 0x1920000:
        q = img.u32(a + 4)
        if q in opd:
            s = img.cstr(p)
            m = s and re.match(r"^(\w+?)exec(\w+)$", s)
            if m:
                natives.append((opd[q][0], m.group(1), m.group(2)))
                give(opd[q][0], "%s::exec%s" % (m.group(1), m.group(2)), "native table at 0x%08X" % a)
for a in range(0x1580400, 0x1787400, 4):
    p = img.u32(a)
    if p and 0x1580000 <= p < 0x1920000 and img.u32(a + 4) in opd:
        s = img.cstr(p)
        m = s and re.match(r"^(\w+?)exec(\w+)$", s)
        if m:
            c = opd[img.u32(a + 4)][0]
            natives.append((c, m.group(1), m.group(2)))
            give(c, "%s::exec%s" % (m.group(1), m.group(2)), "native table at 0x%08X" % a)
print("%d script natives" % len(natives))

# ---- 2b. script opcodes and numbered natives: GRegisterNative(number, pointer) in the static initialisers.
#          The names of the opcodes under 0x60 are the UnrealScript bytecode's, as its public documentation lists them.
GREGISTER_NATIVE = 0x899d0
OPCODES = dict(enumerate(
    "LocalVariable InstanceVariable DefaultVariable StateVariable Return Switch Jump JumpIfNot Stop Assert Case Nothing "
    "LabelTable GotoLabel EatReturnValue Let DynArrayElement New ClassContext MetaCast LetBool EndParmValue "
    "EndFunctionParms Self Skip Context ArrayElement VirtualFunction FinalFunction IntConst FloatConst StringConst "
    "ObjectConst NameConst RotationConst VectorConst ByteConst IntZero IntOne True False NativeParm NoObject op2B "
    "IntConstByte BoolVariable DynamicCast Iterator IteratorPop IteratorNext StructCmpEq StructCmpNe UnicodeStringConst "
    "StructMember DynArrayLength GlobalFunction PrimitiveCast DynArrayInsert ReturnNothing EqualEqual_DelDel "
    "NotEqual_DelDel EqualEqual_DelFunc NotEqual_DelFunc EmptyDelegate DynArrayRemove DebugInfo DelegateFunction "
    "DelegateProperty LetDelegate Conditional DynArrayFind DynArrayFindStruct LocalOutVariable DefaultParmValue "
    "EmptyParmValue InstanceDelegate op4C op4D op4E op4F op50 InterfaceContext InterfaceCast EndOfScript DynArrayAdd "
    "DynArrayAddItem DynArrayRemoveItem DynArrayInsertItem DynArrayIterator DynArraySort JumpIfFilterEditorOnly "
    "op5B op5C op5D op5E op5F".split()))
numbered = []
for f in {f for f, t, k in calls if t == GREGISTER_NATIVE}:
    for pc, k, v in scan(img, f, end_of[f], toc_of.get(f) or 0x1981078, (GREGISTER_NATIVE,)):
        if k == "args" and 3 in v[1] and 4 in v[1]:
            q = img.u32(v[1][4])
            if q in opd:
                num = v[1][3] if v[1][3] < 0x10000 else -1
                numbered.append((num, opd[q][0]))
                if num in OPCODES:
                    give(opd[q][0], "UObject::exec%s (opcode 0x%02X)" % (OPCODES[num], num), "GRegisterNative(0x%02X)" % num)
print("%d registered natives, %d of them with a number" % (len(numbered), sum(n >= 0 for n, f in numbered)))

# ---- 3. import stubs
for a, n in stub_name.items():
    if a in kinds:
        fset.add(a)
        give(a, n, "import stub")

# ---- 4. class registration: a function that uses a class-like wide string and the address of a descriptor whose
#         function stores a vtable to offset 0 of an object (the engine's InternalConstructor -> C++ constructor)
wide = {}
for m in re.finditer(rb"(?:\x00[\x20-\x7e]){3,80}\x00\x00", data):
    for lo, hi, oo in img.segs:
        if oo <= m.start() < oo + hi - lo:
            wide[lo + m.start() - oo] = m.group()[:-2].decode("utf-16-be")
            break
strings_of = collections.defaultdict(list)
for f, s in consts.items():
    for c in s:
        t = wide.get(c) or (img.cstr(c) if RO_LO <= c < RO_HI else None)
        if t and len(t) >= 3:
            strings_of[f].append(t)

callees = collections.defaultdict(set)
for f, t, k in calls:
    callees[f].add(t)


def first_vtable(f, depth=0, seen=None):
    """The vtable f (or what it calls or jumps to) stores last to offset 0 of the object in r3."""
    seen = seen if seen is not None else set()
    if f in seen or depth > 3:
        return None
    seen.add(f)
    got = [c for pc, c, off in vstores.get(f, []) if off == 0 and c in vt]
    if got:
        return got[-1]
    for t in sorted(callees.get(f, ())):
        g = first_vtable(t, depth + 1, seen)
        if g:
            return g
    return None


classes, class_size = {}, {}
UCLASS_CTOR = 0x234dc        # the engine's UClass constructor: r5 = the object's size, r8 = the class's name
for f in {f for f, t, k in calls if t == UCLASS_CTOR}:
    n = size = None
    for pc, k, v in scan(img, f, end_of[f], toc_of.get(f) or 0x1981078, (UCLASS_CTOR,)):
        if k == "args":
            n, size = img.cstr(v[1].get(8, 0)), v[1].get(5)
    if not n:
        continue
    ds = [c for c in consts[f] if c in opd]
    v = ctor = None
    for d in sorted(ds):
        v = first_vtable(opd[d][0])
        if v:
            ctor = opd[d][0]
            break
    classes[n] = (f, ctor, v)
    class_size[n] = size
print("%d classes by registration; %.0f s" % (len(classes), time.time() - t0))
native_prefix = {}
for c, cls, fn in natives:
    native_prefix[cls[1:]] = cls[0]
vt_class = {}
for n, (f, ctor, v) in classes.items():
    full = native_prefix.get(n, "U") + n
    if v:
        vt_class.setdefault(v, full)
    give(f, full + "::StaticClass (registration)", "uses the class name L\"%s\" and its constructor" % n)
    if ctor:
        give(ctor, full + "::InternalConstructor", "registered with class L\"%s\"" % n)

# a table's slots: named by the class with the fewest slots sharing the function (the base-most), else left
slot_users = collections.defaultdict(list)
for v, fs in vt.items():
    for i, f in enumerate(fs):
        slot_users[f].append((v, i))
for f, us in slot_users.items():
    cl = sorted({(len(vt[v]), vt_class[v], i) for v, i in us if v in vt_class})
    if cl:
        n, c, i = cl[0]
        give(f, "%s::vslot_%03X" % (c, i * 4), "slot 0x%X of the vtable of %s%s" % (
            i * 4, c, "" if len(cl) == 1 else " and %d more classes" % (len(cl) - 1)))
    elif len(us) <= 3:
        v, i = us[0]
        give(f, "vt_%08X::slot_%03X" % (v, i * 4), "slot 0x%X of the unnamed vtable 0x%08X" % (i * 4, v))

# ---- modules: from strings, natives and names, spread to neighbours in the same stretch of code
rules = [
    ("PhysX", r"PhysX|Nx[A-Z]|novodex|\bNp[A-Z]\w+\.cpp|\\PhysX|SPURS task set|D6Joint|ConvexMesh|fluids?\b.*SPU"),
    ("Bink", r"Bink|bink"), ("SpeedTree", r"SpeedTree SDK|SpeedTree/|\.srt\b"), ("FaceFX", r"FaceFX|FxArchive|OC3"),
    ("SQEX sound", r"superactive|MultiStream|SSCF|SoundDriver|akb"), ("zlib", r"deflate|inflate 1|incorrect header check"),
    ("SQEX03 game", r"^[UA]?Sqex03"), ("Edge", r"^edge[A-Z]"), ("libpng", r"libpng|png_"),
    ("sys net", r"cellHttp|sceNp|XMPP"),
]
mod, mod_why = {}, {}
for f in fset:
    txt = strings_of.get(f, [])
    n = name.get(f, "")
    for m, rx in rules:
        hit = next((t for t in txt if re.search(rx, t)), None) or (n if re.search(rx, n) else None)
        if hit:
            mod[f], mod_why[f] = m, "%r" % hit[:60]
            break
    else:
        if re.match(r"^[UA][A-Z]\w+::", n):
            mod[f], mod_why[f] = ("SQEX03 game" if "Sqex03" in n else "UE3"), n
known = sorted(f for f in mod if f in end_of)
for f in funcs:
    if f in mod or not known:
        continue
    i = bisect.bisect_left(known, f)
    lo = known[i - 1] if i else None
    hi = known[i] if i < len(known) else None
    if lo and hi and mod[lo] == mod[hi] and hi - lo < 0x8000:
        mod[f], mod_why[f] = mod[lo], "between 0x%08X and 0x%08X" % (lo, hi)
    elif lo and f - lo < 0x3000 and (not hi or f - lo < hi - f):
        mod[f], mod_why[f] = mod[lo] + "?", "near 0x%08X" % lo

# ---- write
ncallers = collections.Counter(t for f, t in {(f, t) for f, t, k in calls})
ncallees = collections.Counter(f for f, t in {(f, t) for f, t, k in calls})
dbp = os.path.join(DB, "functions.sqlite")
if os.path.exists(dbp):
    os.remove(dbp)
db = sqlite3.connect(dbp)
db.executescript("""
create table functions(addr integer primary key, end integer, size integer, unit integer, kind text, opd integer, toc integer,
  callers integer, callees integer, icalls integer, name text, evidence text, module text, module_evidence text);
create table calls(caller integer, callee integer, how text);
create table refs(func integer, addr integer, how text);
create table strings(func integer, text text);
create table vtables(vtable integer, slot integer, func integer, class text);
create table classes(class text, registration integer, constructor integer, vtable integer, size integer);
create table natives(number integer, func integer);
create table tails(addr integer primary key, func integer, unit integer);
""")
allf = sorted(fset | set(funcs))
rows = []
for f in allf:
    e = end_of.get(f, f + 0x38)
    rows.append((f, e, e - f, lift.get(f), kinds.get(f, "import"), rev.get(f, [None])[0], toc_of.get(f), ncallers[f], ncallees[f],
                 icalls[f], name.get(f), why.get(f), mod.get(f), mod_why.get(f)))
db.executemany("insert into functions values(?,?,?,?,?,?,?,?,?,?,?,?,?,?)", rows)
db.executemany("insert into calls values(?,?,?)", sorted(set(calls)))
db.executemany("insert into refs values(?,?,?)", sorted(set(refs) | {(f, c, "const") for f, s in consts.items() for c in s}))
db.executemany("insert into strings values(?,?)", [(f, t) for f, ts in strings_of.items() for t in sorted(set(ts))])
db.executemany("insert into vtables values(?,?,?,?)", [(v, i * 4, f, vt_class.get(v)) for v, fs in vt.items() for i, f in enumerate(fs)])
db.executemany("insert into classes values(?,?,?,?,?)", [(n, f, c, v, class_size.get(n)) for n, (f, c, v) in classes.items()])
db.executemany("insert into natives values(?,?)", sorted(set(numbered)))
db.executemany("insert into tails values(?,?,?)", [(a, func_at(a), lift[a]) for a in tails])
db.executescript("create index i1 on calls(caller); create index i2 on calls(callee); create index i3 on refs(addr);"
                 "create index i4 on refs(func); create index i5 on strings(func); create index i6 on vtables(func);")
db.commit()
with open(os.path.join(DB, "functions.tsv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("addr\tend\tsize\tunit\tkind\tcallers\tcallees\ticalls\tname\tevidence\tmodule\tmodule_evidence\n")
    for r in rows:
        f.write("\t".join(["%08X" % r[0], "%08X" % r[1], str(r[2]), "" if r[3] is None else str(r[3]), r[4], str(r[7]), str(r[8]),
                           str(r[9])] + [("" if x is None else str(x)).replace("\t", " ").replace("\n", " ") for x in r[10:]]) + "\n")
n_named = sum(1 for r in rows if r[10])
good = sum(1 for r in rows if r[10] and not re.match(r"^vt_[0-9A-F]{8}::", r[10]))
print("%d functions written; %d named (%d by something better than an unnamed vtable's slot); %d with a module; %.0f s" % (
    len(rows), n_named, good, sum(1 for r in rows if r[12]), time.time() - t0))
