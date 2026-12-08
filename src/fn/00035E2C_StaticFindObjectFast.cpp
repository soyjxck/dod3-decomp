// D3FN 00035E2C StaticFindObjectFast ret=r3 depth=2 state=wip
// UObject::StaticFindObjectFastInternal (class, outer, name as one 64-bit register, exact class, any package, exclusive
// flags as 64 bits) (12 callers). With an outer: the chain of GObjHashOuter (019EC21C) at (index ^ number ^ outer >> 4)
// & 0x7FFF, next at 0x10, the outer (0x28) required; without: GObjHash (019CC21C) at (index ^ number) & 0x7FFF, next at
// 4, the outer (0) required unless any package. A candidate's name (0x2C, 0x30; an object with no index (0x20 = -1) is
// named "<uninitialized>" by FName::Init 000179BC, in the frame as the original does) must equal the name, its flags (8)
// share none with the exclusive flags (and those must not be all ones), and with a class: its class (0x34) is it, or
// unless exact derives from it (super at 0x40). The first match, or 0.
// D3ALSO 000179BC
#include "cpu/decomp.h"

template <class M> void d3_StaticFindObjectFast(ppu_context* ctx)
{
    const uint32_t cls = (uint32_t)ctx->gpr[3], outer = (uint32_t)ctx->gpr[4];
    const uint64_t name = ctx->gpr[5], excl = ctx->gpr[8];
    const uint32_t exact = (uint32_t)ctx->gpr[6], any = (uint32_t)ctx->gpr[7];
    const uint32_t h = (uint32_t)(name >> 32) ^ (uint32_t)name;
    const bool by_outer = outer != 0;
    const uint32_t bucket = by_outer ? 0x019EC21Cu + (((h ^ (uint32_t)((int32_t)outer >> 4)) & 0x7FFF) << 2)
                                     : 0x019CC21Cu + ((h & 0x7FFF) << 2);
    const uint32_t next = by_outer ? 0x10 : 4, slot = by_outer ? 0x78 : 0x70;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xC0);
    for (uint32_t o = M::r32(bucket); o; o = M::r32(o + next)) {
        uint64_t on;
        if (M::r32(o + 0x20) != 0xFFFFFFFFu)
            on = (uint64_t)M::r32(o + 0x2C) << 32 | M::r32(o + 0x30);
        else {
            ctx->gpr[1] = fr;
            ctx->gpr[3] = fr + slot;
            ctx->gpr[4] = 0x016349A4;
            ctx->gpr[5] = 0;
            ctx->gpr[6] = 1;
            ctx->gpr[7] = 1;
            D3_CALL(M, ctx, 000179BC);
            ctx->gpr[1] = sp;
            on = (uint64_t)M::r32(fr + slot) << 32 | M::r32(fr + slot + 4);
        }
        if (on != name || (M::r64(o + 8) & excl) || excl == ~0ull) continue;
        if ((by_outer || !any) && M::r32(o + 0x28) != outer) continue;
        bool ok = true;
        if (cls) {
            if (exact)
                ok = M::r32(o + 0x34) == cls;
            else {
                ok = false;
                for (uint32_t c = M::r32(o + 0x34); c; c = M::r32(c + 0x40))
                    if (c == cls) {
                        ok = true;
                        break;
                    }
            }
        }
        if (ok) {
            ctx->gpr[3] = o;
            return;
        }
    }
    ctx->gpr[3] = 0;
}
template void d3_StaticFindObjectFast<MemDirect>(ppu_context*);
template void d3_StaticFindObjectFast<MemOverlay>(ppu_context*);
