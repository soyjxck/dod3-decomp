// D3FN 003A6D20 GatherAttachedByKind ret=none depth=2 state=wip
// (owner, lists) (5 callers): each entry of the owner's list (0x13C, count 0x140) that passes 003A6FF4's filter (set;
// bit 0x4000000 of 0xAC different from the owner's 0x14C; no 0x8000000 of 0xAC; no 0x20000000 of 8) is added to the
// lists' word array at 0x18, and by its kind byte (0x95): 2 once more there, 3 to the array at 0x30, 4 to the one at
// 0x48 (TArray growth through 00010390 and APP_REALLOC). Then the owner's list is emptied as 003A6FF4 empties it.
// D3ALSO 00010390 0001028C
#include "cpu/decomp.h"

template <class M> void d3_GatherAttachedByKind(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], l = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const auto call = [&](bool slack, uint64_t a, uint64_t b, uint64_t c) {
        ctx->gpr[1] = sp - 0xB0;
        ctx->gpr[3] = a;
        ctx->gpr[4] = b;
        ctx->gpr[5] = c;
        if (slack) D3_CALL(M, ctx, 00010390);
        else D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = sp;
        return (uint32_t)ctx->gpr[3];
    };
    const auto add = [&](uint32_t a, uint32_t v) {
        const uint32_t i = M::r32(a + 4), max = M::r32(a + 8);
        M::w32(a + 4, i + 1);
        if ((int32_t)(i + 1) > (int32_t)max) {
            const uint32_t nm = call(true, (uint64_t)(int64_t)(int32_t)(i + 1), (uint64_t)(int64_t)(int32_t)max, 4);
            const uint32_t d = M::r32(a);
            M::w32(a + 8, nm);
            if (d | nm) M::w32(a, call(false, d, nm << 2, 8));
        }
        const uint32_t at = M::r32(a) + (i << 2);
        if (at) M::w32(at, v);
    };
    for (int32_t i = 0; i < (int32_t)M::r32(o + 0x140); i++) {
        const uint32_t e = M::r32(M::r32(o + 0x13C) + (uint32_t)i * 4u);
        if (!e) continue;
        const uint32_t f = M::r32(e + 0xAC);
        if ((int32_t)(f >> 26 & 1) == (int32_t)M::r32(o + 0x14C) || (f >> 27 & 1) || (M::r32(e + 8) >> 29 & 1))
            continue;
        add(l + 0x18, e);
        const uint32_t k = M::r8(e + 0x95);
        if (k == 2) add(l + 0x18, e);
        else if (k == 3) add(l + 0x30, e);
        else if (k == 4) add(l + 0x48, e);
    }
    const uint32_t cap = M::r32(o + 0x144);
    M::w32(o + 0x140, 0);
    if (cap) {
        const uint32_t p = M::r32(o + 0x13C);
        M::w32(o + 0x144, 0);
        if (p) M::w32(o + 0x13C, call(false, p, 0, 8));
    }
}
template void d3_GatherAttachedByKind<MemDirect>(ppu_context*);
template void d3_GatherAttachedByKind<MemOverlay>(ppu_context*);
