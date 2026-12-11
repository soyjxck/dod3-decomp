// D3FN 008AF3D4 SetPixelConstants ret=r3,r4,f1 depth=1
// Set pixel shader constants: (shader, -, byte offset, byte count, data). Into the block the next draw takes, and marked.
// The original copies word by word through f1 and leaves: f1 the last word copied (as lfs loads it; untouched when the
// count is 0 or less), r3 0x01A30000, r4 the flags word it wrote. Its callers hand f1 on into virtual calls and up to
// theirs (1458 call sites), so all three are left as the original leaves them.
#include "cpu/decomp.h"
#include <string.h>

template <class M> void d3_SetPixelConstants(ppu_context* ctx)
{
    uint32_t to = 0x01A53C00 + ((uint32_t)ctx->gpr[5] & ~15u), from = (uint32_t)ctx->gpr[7];
    int32_t n = (int32_t)ctx->gpr[6];
    if (n > 0) {
        const uint32_t last = M::r32(from + (((uint32_t)n + 3) & ~3u) - 4);
        float ft;
        memcpy(&ft, &last, 4);
        ctx->fpr[1] = ft;
    }
    if (n == 16) M::move(to, from, 16);
    else {
        for (; n > 12; n -= 16, to += 16, from += 16) M::move(to, from, 16);
        for (; n > 0; n -= 4, to += 4, from += 4) M::w32(to, M::r32(from));
    }
    const uint64_t flags = M::r64(0x01A2A7E0) | 8;
    M::w64(0x01A2A7E0, flags);
    ctx->gpr[3] = 0x01A30000;
    ctx->gpr[4] = flags;
}
template void d3_SetPixelConstants<MemDirect>(ppu_context*);
template void d3_SetPixelConstants<MemOverlay>(ppu_context*);
