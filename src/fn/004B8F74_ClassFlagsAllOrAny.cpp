// D3FN 004B8F74 ClassFlagsAllOrAny ret=r3 state=wip
// (object) (4 callers): with the flags at 0x18 of the object's 0 (bit 0 set): 1 when they lack a bit of the mask at
// 01A1D060 (3, set on first use with its flag 01A1D050), or share one with the mask at 01A1D070 (0, likewise with
// 01A1D058); else 0.
#include "cpu/decomp.h"

template <class M> void d3_ClassFlagsAllOrAny(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!M::r8(0x01A1D050)) {
        M::w32(0x01A1D060, 3);
        M::w8(0x01A1D050, 1);
    }
    const uint32_t m = M::r32(0x01A1D060);
    if (m - ((M::r32(M::r32(s) + 0x18) | 1) & m)) {
        ctx->gpr[3] = 1;
        return;
    }
    if (!M::r8(0x01A1D058)) {
        M::w32(0x01A1D070, 0);
        M::w8(0x01A1D058, 1);
    }
    ctx->gpr[3] = (M::r32(M::r32(s) + 0x18) | 1) & M::r32(0x01A1D070) ? 1 : 0;
}
template void d3_ClassFlagsAllOrAny<MemDirect>(ppu_context*);
template void d3_ClassFlagsAllOrAny<MemOverlay>(ppu_context*);
