// D3FN 00A3738C AIManagerTotal ret=r3 state=wip
// ASqex03AIManager slot 0x3A8: the cached total at 0x1F0, or, while it is -1, the sum of the positive counts at
// 0x1E0..0x1EC, cached and returned.
#include "cpu/decomp.h"

template <class M> void d3_AIManagerTotal(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    uint32_t t = M::r32(s + 0x1F0);
    if (t == 0xFFFFFFFFu) {
        t = 0;
        for (uint32_t k = 0; k < 16; k += 4) {
            const int32_t n = (int32_t)M::r32(s + 0x1E0 + k);
            if (n > 0) t += (uint32_t)n;
        }
        M::w32(s + 0x1F0, t);
    }
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)t;
}
template void d3_AIManagerTotal<MemDirect>(ppu_context*);
template void d3_AIManagerTotal<MemOverlay>(ppu_context*);
