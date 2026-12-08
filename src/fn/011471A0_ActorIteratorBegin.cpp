// D3FN 011471A0 ActorIteratorBegin ret=none state=wip
// An actor iterator's constructor (iterator) (1 caller): { actor index 0, level index 4, ended 8, steps 0xC, actor
// 0x10 } set to the world's (0199B880) first actor that is not null, over its levels (0x44, count 0x48: actors at
// 0x2A8, count 0x2AC), skipping a level whose word at 0x388 is set while the global at 019BD6EC is 0. Every actor slot
// looked at counts a step; past the last level the iterator ends (index 0, ended 1). Counts and pointers are read when
// and where the original reads them (its prefetch reads left out: they have no effect).
#include "cpu/decomp.h"

template <class M> void d3_ActorIteratorBegin(ppu_context* ctx)
{
    const uint32_t it = (uint32_t)ctx->gpr[3];
    M::w32(it + 0x10, 0);
    M::w32(it, 0xFFFFFFFFu);
    M::w32(it + 4, 0);
    M::w32(it + 8, 0);
    M::w32(it + 0xC, 0);
    uint32_t level = M::r32(M::r32(M::r32(0x0199B880) + 0x44));
    int32_t n = (int32_t)M::r32(level + 0x2AC), idx = -1, lvl = 0;
    uint32_t steps = 0, cur = 0;
    const auto skipped = [&]() { return M::r32(level + 0x388) && !M::r32(0x019BD6EC); };
    enum { kTop, kNextLevel, kCheck } state = kTop;
    for (;;) {
        if (state == kTop) {
            if (!skipped() && ++idx < n) state = kCheck;
            else state = kNextLevel;
            continue;
        }
        if (state == kNextLevel) {
            lvl++;
            const uint32_t world = M::r32(0x0199B880);
            M::w32(it + 4, (uint32_t)lvl);
            if (!(lvl < (int32_t)M::r32(world + 0x48))) {
                M::w32(it + 4, 0);
                idx = 0;
                M::w32(it + 8, 1);
                cur = 0;
                break;
            }
            level = M::r32(M::r32(world + 0x44) + (uint32_t)lvl * 4u);
            n = (int32_t)M::r32(level + 0x2AC);
            if (skipped()) {
                state = kTop;
                continue;
            }
            idx = 0;
            state = n <= 0 ? kTop : kCheck;
            continue;
        }
        M::w32(it + 0xC, ++steps);
        cur = M::r32(M::r32(level + 0x2A8) + (uint32_t)idx * 4u);
        if (cur) break;
        state = kTop;
    }
    M::w32(it + 0x10, cur);
    M::w32(it, (uint32_t)idx);
}
template void d3_ActorIteratorBegin<MemDirect>(ppu_context*);
template void d3_ActorIteratorBegin<MemOverlay>(ppu_context*);
