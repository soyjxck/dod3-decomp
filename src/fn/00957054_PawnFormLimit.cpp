// D3FN 00957054 PawnFormLimit ret=r3 state=wip
// ASqex03GamePawn slot 0x7FC (21 classes): for form 1 or 2 (the byte at 0x102D) the class data's (0x5E8) count at 0xFC
// or 0x100 when above 0, else 8.
#include "cpu/decomp.h"

template <class M> void d3_PawnFormLimit(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t b = M::r8(s + 0x102D);
    int32_t r = 8;
    if (b == 1 || b == 2) {
        const int32_t v = (int32_t)M::r32(M::r32(s + 0x5E8) + (b == 1 ? 0xFC : 0x100));
        if (v > 0) r = v;
    }
    ctx->gpr[3] = (uint64_t)(int64_t)r;
}
template void d3_PawnFormLimit<MemDirect>(ppu_context*);
template void d3_PawnFormLimit<MemOverlay>(ppu_context*);
