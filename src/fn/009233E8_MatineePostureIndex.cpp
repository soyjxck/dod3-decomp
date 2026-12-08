// D3FN 009233E8 MatineePostureIndex ret=r3 state=wip
// USqex03MatineeInterpTrack_RtpeBasePosture (track, base, count): with a negative count the owner's (0x438) 0x40; -1
// when that is negative or above 47; else base + 5 * the number of the first count entries (256 bytes each, at
// 0x438 -> 0x148 -> 0x218) with a word at 0x80. Sign-extended.
#include "cpu/decomp.h"

template <class M> void d3_MatineePostureIndex(ppu_context* ctx)
{
    const uint32_t t = (uint32_t)ctx->gpr[3];
    int32_t n = (int32_t)ctx->gpr[5];
    if (n < 0) n = (int32_t)M::r32(M::r32(t + 0x438) + 0x40);
    if (n < 0 || n > 47) {
        ctx->gpr[3] = ~0ull;
        return;
    }
    int32_t k = 0;
    for (int32_t i = 0; i < n; i++)
        if (M::r32(M::r32(M::r32(M::r32(t + 0x438) + 0x148) + 0x218) + (uint32_t)i * 256u + 0x80)) k++;
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)((uint32_t)k * 5u + (uint32_t)ctx->gpr[4]);
}
template void d3_MatineePostureIndex<MemDirect>(ppu_context*);
template void d3_MatineePostureIndex<MemOverlay>(ppu_context*);
