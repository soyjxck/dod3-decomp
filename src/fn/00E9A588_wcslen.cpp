// D3FN 00E9A588 wcslen ret=r3 depth=1
// The number of 16-bit letters before the zero.
#include "cpu/decomp.h"
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#define D3_WCSLEN_SSE 1
#endif

template <class M> void d3_wcslen(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    uint32_t p = s;
#ifdef D3_WCSLEN_SSE
    if (!(s & 1)) {
        uint32_t skip = s & 15;                 // bytes of the first block that are before the string
        p = s & ~15u;
        for (;; p += 16, skip = 0) {            // whole 16-byte blocks: never across a page
            __m128i v;
            M::rd(p, &v, 16);
            const unsigned zero = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi16(v, _mm_setzero_si128())) >> skip;
            if (zero) {
                p += skip + (uint32_t)__builtin_ctz(zero);
                break;
            }
        }
        ctx->gpr[3] = (p - s) >> 1;
        return;
    }
#endif
    while (M::r16(p)) p += 2;
    ctx->gpr[3] = (uint32_t)((int32_t)(p - s) >> 1);
}
template void d3_wcslen<MemDirect>(ppu_context*);
template void d3_wcslen<MemOverlay>(ppu_context*);
