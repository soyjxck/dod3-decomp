# dod3-decomp

A functional decompilation of parts of **Drakengard 3** (PlayStation 3), for
[Drakengard 3 Recompiled](https://github.com/soyjxck/dod3-recomp) (dod3-recomp).

dod3-recomp runs the game's PowerPC code as C++ produced by a static
recompiler (the "lift"): one line of C++ for each machine instruction. This
repository holds hand-written C++ for some of the game's hottest functions that
does exactly what the lifted code does, only faster. dod3-recomp hooks those
functions and runs these bodies instead, and it can check every call against
the lifted body while the game runs.

It is not a matching decompilation: nothing here tries to produce the
original machine code. The measure is the same results, bit for bit, in less
time.

**Status: work in progress.** 267 functions in 240 files under `src/fn`, with
shared layouts and helpers in `src/d3`: 250 in use, 17 marked `state=wip` and
left out of the build. Mostly the script interpreter, animation and skeletal
meshes, particles, actors and pawns, collision, lights and shadows, and the
render thread's passes and draw state.

Some bodies are written in x86 AVX2 and FMA intrinsics (the collision trees,
skinning, shadow fitting). On x86 they need a processor with both, or they
fall back to the lifted code (the NoAVX2 builds); on arm64 (macOS, Android)
they run through [SIMDe](https://github.com/simd-everywhere/simde) (MIT,
vendored in `src/simde`), with its multiply-subtract forms made fused in
`src/d3/simd.h` so the results match x86's bit for bit.

## What you need

- Your own copy of the game, and a working build of
  [dod3-recomp](https://github.com/soyjxck/dod3-recomp) from source (0.7.2 or
  later; the hook is `src/cpu/decomp.h` there), with its lift
  (`recompiled_101/`). Follow its `docs/BUILDING.md`.
- Python 3.
- To check single functions offline (`tools/try.py`): Windows, LLVM's clang-cl
  and the Visual Studio 2022 Build Tools.

**No game data is in this repository**: no files of the game, no recorded
calls, no disassembly. The tools read everything they need from your own copy
and your own lift, and what they make stays out of git (`.gitignore`).

## Building dod3-recomp with these bodies

1. Make a copy of the lift in which the hooked functions are renamed, and the
   hooks for this repository's bodies:

       D3_LIFT=<dod3-recomp>/recompiled_101 D3_LIFT_OUT=<somewhere>/recompiled_101_hooked python -I tools/gen.py

   `D3_LIFT` is only read. `gen.py` writes the renamed lift to `D3_LIFT_OUT`
   (the 14 lifted files and `ppu_recomp.h`, about 600 MB) and generates
   `src/gen/` here: `hooks.cpp` (the hooks and their table) and `check_NN.cpp`
   (copies of the lifted bodies the check compares with, about 85 MB). It takes
   some 20 seconds. Run it again after adding a file to `src/fn` or changing a
   D3FN line; only changed lift files are written again.

2. Configure dod3-recomp in a build folder of its own (a build folder keeps
   `RECOMP_DIR` in its cache) with the renamed lift and this repository's
   `src`:

       cmake -B build-decomp <dod3-recomp's usual options> -DRECOMP_DIR=<somewhere>/recompiled_101_hooked -DDOD3_DECOMP_DIR=<this clone>/src
       cmake --build build-decomp

   `DOD3_DECOMP_DIR` compiles `src/fn/*.cpp` and `src/gen/*.cpp` with the lifted
   code's floating-point options.

## Running and checking in the game

A build with native bodies takes these environment variables
(dod3-recomp's `docs/DEBUGGING.md` has the details):

| | |
|---|---|
| `DOD3_DECOMP=native` | the native bodies (the default) |
| `DOD3_DECOMP=lifted` | the lifted bodies, as a build without this repository |
| `DOD3_DECOMP=check` | both on every call, each over an overlay of the same memory; every byte written outside the dead stack and the result registers are compared, then the lifted function runs for real. Differences are printed and counted. `DOD3_DECOMP_EVERY=<n>` checks one call in n, `DOD3_DECOMP_FROM=<s>` starts after s seconds, `DOD3_DECOMP_SHOW=<n>` prints the first n differing calls of each function |
| `DOD3_DECOMP=time` | the cycles of either body |
| `DOD3_DECOMP=record` | records calls for the offline check: `DOD3_DECOMP_REC=<file>`, `DOD3_DECOMP_REC_MAX=<n>` calls a function |
| `DOD3_AB=decomp` | switches between native and lifted bodies every few seconds in one run and reports the frame time and each thread's CPU time in either state |

`<name>=<what>,...` in `DOD3_DECOMP` applies a mode to some functions only.
A few minutes of play with `DOD3_DECOMP=check` and no differences is the test a
body has to pass before it is used.

## Checking one function offline

`tools/try.py <address>` builds one function's native body together with the
lifted body and what it calls, and replays recorded calls through both: all
memory written and the result registers must match. It then changes the
recorded calls (`--fuzz n`) and times both bodies. No game and no full build are
needed.

1. Record calls in the game: `DOD3_DECOMP=record DOD3_DECOMP_FROM=60
   DOD3_DECOMP_REC=<all.rec>`, with the game's console output saved to a file.
   The functions in `lists/record_hooks.txt` are hooked for this even without a
   native body.
2. Split them into one file a function: `python -I tools/split_rec.py <all.rec>
   <console output>` (into `D3_REC`, by default `work/rec`).
3. `python -I tools/inventory.py` once, for `show.py` (the function inventory,
   from your executable and ps3recomp's `ppu_loader.py` output).
4. `python -I tools/try.py <address>`.

`tools/config.py` lists the environment variables the tools read (`D3_GAME`,
`D3_LIFT`, `D3_REC`, ...). [CONTRIBUTING.md](CONTRIBUTING.md) explains how a
body is written and what PASS means.

## Layout

| | |
|---|---|
| `src/fn/` | one native body (or a tight group) a file, named `<address>_<name>.cpp`, with its `// D3FN` line |
| `src/d3/` | layouts and helpers the bodies share |
| `lists/record_hooks.txt` | functions hooked only so that their calls can be recorded |
| `lists/check_also.txt` | functions the check copies besides the hooked ones (reached through pointers) |
| `tools/gen.py`, `lift.py` | the hooks, the renamed lift and the check's copies |
| `tools/try.py`, `guard.py`, `replay/` | the offline check |
| `tools/split_rec.py` | recordings, one file a function |
| `tools/inventory.py`, `ppcimg.py`, `show.py` | the function inventory and what is known of a function |
| `tools/made_calls/` | helpers for calls made by hand and for planting bugs |

## Legal

MIT, see [LICENSE](LICENSE). Drakengard 3 belongs to its owners; nothing of the
game is included, and you need your own copy. This project is not affiliated
with or endorsed by them.
