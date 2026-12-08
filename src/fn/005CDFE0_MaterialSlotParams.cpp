// D3FN 005CDFE0 MaterialSlotParams ret=r3 state=wip
// (proxy, element): the parameters an element (24 bytes each at 4) draws with: its material's (0x34 -> 0xF8, one word
// per element) at +12, unless the element is set (0x14), of kind 1 (0xC) and names a valid entry (0x10) of the
// material's 156-byte table (0xD4, count 0xD8) whose count at 0x78 is above 0: then that entry's at +116.
#include "cpu/decomp.h"

template <class M> void d3_MaterialSlotParams(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], i = (uint32_t)ctx->gpr[4];
    const uint32_t m = M::r32(M::r32(M::r32(s + 0x34) + 0xF8) + (i << 2));
    const uint32_t e = M::r32(s + 4) + i * 24u;
    if (M::r32(e + 0x14) && M::r32(e + 0xC) == 1) {
        const int32_t k = (int32_t)M::r32(e + 0x10);
        if (k >= 0 && k < (int32_t)M::r32(m + 0xD8)) {
            const uint32_t t = M::r32(m + 0xD4) + (uint32_t)k * 156u;
            if ((int32_t)M::r32(t + 0x78) > 0) {
                ctx->gpr[3] = (uint64_t)t + 116;
                return;
            }
        }
    }
    ctx->gpr[3] = (uint64_t)m + 12;
}
template void d3_MaterialSlotParams<MemDirect>(ppu_context*);
template void d3_MaterialSlotParams<MemOverlay>(ppu_context*);
