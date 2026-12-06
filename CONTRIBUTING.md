# Contributing

The goal is speed. A native body replaces a slow, machine-translated ("lifted")
function with hand-written C++ that does exactly the same thing, faster. It does
not try to match the original machine code.

Use only what the executable shows and public knowledge of the engine (Unreal
Engine 3). No leaked source, no leaked SDK, no code copied from other projects
whose licence does not allow it (this repository is MIT). Never commit game
data: no files of the game, no dumps, no recordings, no long disassembly
listings. Short addresses and function names are fine.

## The short version

1. `python -I tools/show.py <address> asm` and `... lifted` show a function's
   code (after `tools/inventory.py` has made the inventory once).
2. Write `src/fn/<ADDRESS>_<name>.cpp`.
3. `python -I tools/try.py <address>` checks it against recorded calls and times
   it (Windows, clang-cl; see the README for recording calls).
4. When it says PASS and it is faster, check it in the game
   (`DOD3_DECOMP=check`) and send a pull request with the numbers.

The tools read their places from environment variables: `tools/config.py`
lists them.

## The source file

    // D3FN 00E9740C memcpy ret=r3 depth=1
    // What it does, in a line or two.
    #include "cpu/decomp.h"

    template <class M> void d3_memcpy(ppu_context* ctx)
    {
        const uint32_t dst = (uint32_t)ctx->gpr[3], src = (uint32_t)ctx->gpr[4];
        M::move(dst, src, (uint32_t)ctx->gpr[5]);
        ctx->gpr[3] = dst;
    }
    template void d3_memcpy<MemDirect>(ppu_context*);
    template void d3_memcpy<MemOverlay>(ppu_context*);

- `ret=` says which registers callers read afterwards: `none`, or `r3`, `r3_64`
  (all 64 bits), `r4`, `f1`, `v2`, joined with commas. `try.py` stops if the
  original hands back a register you did not name. When you have looked at every
  caller and none reads it, write `unused=r3`.
- `state=wip` at the end of the D3FN line keeps unfinished work out of the
  game's build. Take it away once the function passes every check.
- `depth=` is how many levels of called functions the check copies (default 3).
- Functions reached through pointers are found and added by `try.py` itself.
  `// D3ALSO <address> ...` adds one by hand.
- The two last lines make both versions: over real memory, and over the check's.
- Helpers used by one file go in that file, in an unnamed namespace. A helper
  worth sharing goes in a header in `src/d3/`, with a name of its own.
- After adding a file or changing a D3FN line, run `tools/gen.py` again.

## Memory

All addresses are 32-bit guest addresses, and guest memory is big-endian. Always
go through `M`:

| | |
|---|---|
| `M::r8 r16 r32 r64(ea)` | load, as a host number |
| `M::w8 w16 w32 w64(ea, v)` | store |
| `d3_rf<M>(ea)`, `d3_wf<M>(ea, f)` | a 32-bit float |
| `M::rd(ea, p, n)`, `M::wr(ea, p, n)` | raw bytes, not swapped |
| `M::move(d, s, n)`, `M::fill(d, byte, n)` | within guest memory |

Keep the guest's stores: every store outside the function's own stack frame must
end up the same. The order may change only if no other thread can see it. Loads
may be dropped or joined. The function's own frame (below `r1`) is scratch: use
local variables.

Never hold a guest pointer as a host pointer.

Do not replace a function that takes locks, waits for another thread or uses
`lwarx`/`stwcx.` unless you keep those exact steps.

`MemDirect` stores skip the SPU reservation test. Never use them for the command
buffer's PUT word, for a lock word, or for anything an SPU job polls. If in
doubt, hand the call to the lifted body.

## Registers

| | |
|---|---|
| `r1` | stack pointer. Leave it as it came |
| `r3`-`r10` | arguments 1-8, results in `r3` (`r4`) |
| `f1`-`f13` | float arguments, result in `f1` |
| `v2`-`v13` | vector arguments, result in `v2` |
| `r14`-`r31`, `f14`-`f31`, `v20`-`v31`, `cr2`-`cr4` | must come back unchanged: just do not touch them |
| the rest | free. Callers do not read them |

- Arguments past the eighth are on the stack at `r1 + 0x70`, 8 bytes each.
- Registers are 64 bits wide. A 32-bit argument may carry rubbish above: use
  `(uint32_t)` or `(int32_t)`.
- `ctx` holds only the registers the lifted function reads. Do not read others.
- Function pointers point at a descriptor: the code address is its first word.
  A virtual call: `vtable = M::r32(object)`, `desc = M::r32(vtable + slot)`,
  `code = M::r32(desc)`.

## Calling other functions

- A known function: `D3_CALL(M, ctx, 000D3370);`
- Through a pointer: `d3_icall<M>(ctx, code);`
- The lifted body of a hooked function, for the calls a native body does not
  take: `D3_LIFTED(M, ctx, ADDR)` (`src/d3/gcm.h`, `v4.h`). Do the common path;
  hand the rare ones over before anything is written. One source file can hold
  only one function that uses it.

Put the arguments in `ctx->gpr[3]`.. first. Give the callee room: lower
`ctx->gpr[1]` by at least 0x70 (a multiple of 16) and put it back afterwards. If
a called function has a native body too, call its C++ directly; that is much
faster. Keep calls at the original stack depth: some functions read bytes of
their frame nobody wrote.

## Floating point

Results must be the same bits. The compiler flags already forbid fusing and
reordering.

- `fadds fsubs fmuls fdivs` on floats: plain `float` arithmetic gives the same.
- `fmadds f, a, c, b` is `a*c + b`, rounded to double and then to float. The
  lifted code computes `(float)fma((double)a, c, b)`. Use `fma1`
  (`src/d3/vec3_exact.h`), or `v4_madd2` (`src/d3/v4.h`) for four at once. Never
  `fmaf` or `_mm_fmadd_ps` for it: they round once, and on values with exact
  ties (points on a grid, halves) that gave 956 wrong results in 2,000 calls.
  `vmaddfp` does round once.
- `fnmsubs` is `-(a*c - b)`. The sign of a zero result matters.
- Double instructions (no `s`) stay `double`.
- `fsel f, a, c, b` is `a >= 0.0 ? c : b` (a NaN picks `b`).
- `fres` and `fre` are lifted as `1.0 / x`; `frsqrte` as `1.0 / sqrt(x)` in double.
- `fctiwz` cuts toward zero and saturates: out of range gives the largest or
  smallest int, and NaN gives the smallest.
- Compares with NaN are false. `bge` after `fcmpu` is "not less than", so it is
  true for NaN: write `!(a < b)`.
- NaN results: the PPC rule (the first NaN operand, made quiet; otherwise
  0x7FF8...) differs from x86's. It only matters if a NaN is really stored.
- Denormals: nothing is flushed to zero on PPU threads. Never change MXCSR.
- Vectors: `vmaddfp d,a,c,b` is one fused step per lane, `_mm_fmadd_ps`.
  `vrefp` is lifted as `1/x` and `vrsqrtefp` as `1/sqrt(x)`, per lane.
  Load four floats with `M::rd` and swap each lane's bytes.
- Read-only constants (1.0, 360) may differ in changed calls: load them from
  their address as the original does.
- SSE4.1, AVX2 and FMA may be used (x86-64-v3). Keep a plain C++ path under
  `#else` if you use intrinsics, for other processors.

## Reading the code

`show.py <address>` gives what is known: name, strings, callers, callees,
vtables. `asm` is the disassembly, and the best thing to read. `lifted` is the
C++ the game runs now: one line per instruction, `goto` for branches,
`PPU_RW32(1, 16, r1 + 0x80, r4)` is a store to `r1 + 0x80`, `PPU_FW64` is a save
in the function's frame. `show.py ... lifted` needs `python -I -X utf8`.

Some entries start a few bytes early, with zeros or two odd words before the real
code. That is padding.

Object layouts you work out belong in a header in `src/d3/`, so the next person
has them. Read the existing ones first: `vec3_exact.h` (`fma1`), `v4.h` (four
floats), `gcm.h`, `draw.h`, `vertex_constants.h` (rendering), `heap.h`
(allocator), `particle.h`, `kdop.h`, `octree_walk.h`, `sat_box_triangle.h`
(collision), `script_vm.h` (objects, classes, properties, frames), `anim_tree.h`
and `bone_atom.h` (animation).

## The check

`try.py <address>` compiles your file with the lifted code and does three things:

1. **Replay.** Every recorded call runs through both. All memory written outside
   the dead stack, and the result registers, must match.
2. **Changed calls.** Recorded calls with some numbers changed (`--fuzz n`, 2000
   by default), and small whole-number arguments changed.
3. **Speed.** Both bodies on real memory, in processor cycles.

`-v` shows more differences, `--only k` runs one call. "A read of memory that is
not recorded" means your code reads something the lifted code does not. That is
a failure: guard it as the original does. Reading a field earlier than the
original does fails the replay too.

It says how many recorded calls a body that does nothing would fail. If that is
almost none, the result is FAIL: the recordings prove nothing. It also lists the
labels of the function that no call reached. Read that code with care: nothing
has tested your version of it.

Recordings miss most rare paths. For a function worth it, make calls by hand:
`tools/made_calls/rec.py` reads and writes recordings, `fill.py` adds memory a
file of made calls lacks, `reach.py` shows the labels reached, `ties.py` turns
floats into exact ties, and `mutate.py` plants bugs one at a time and says which
the check noticed. Look at what nothing notices line by line.

What the replay cannot show: paths no call took, an option that was the same in
every recording, other threads, and functions it gave up on (imports, system
calls). The game's own check (`DOD3_DECOMP=check`, see the README) compares
millions of calls and is the last word.

## Done means

- PASS with `--fuzz 20000`, and you have read every path the recordings do not
  cover.
- It is faster: at least 1.3 times in the replay. (The replay has warm caches and
  no other work around it, so the real gain in the game is usually smaller.) If
  it is not, try the larger function around it. "No gain" is a useful result
  too: say so in an issue, with the numbers.
- No differences in the game's check over a few minutes of play.
- The numbers (calls compared, speed) in the commit message.

## Where speed comes from

Removing page tests and byte swaps gives a little. The big gains come from
structure: keeping values in locals over a loop, calling a small function's C++
directly, doing four floats at once, not looking up the same thing twice, and
replacing an interpreter loop or a virtual call per element by a direct one. Look
at who calls the function: often the caller's loop is the thing to rewrite. Small
getters on their own gain next to nothing.
