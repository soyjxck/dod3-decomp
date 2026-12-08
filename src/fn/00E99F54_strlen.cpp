// D3FN 00E99F54 strlen ret=r3 depth=1 state=wip
// The number of bytes before the zero (206 callers): the C library's strlen (bytes up to an 8-byte boundary, then
// 8-byte words with the zero-byte test); any correct strlen gives the same count.
#include "cpu/decomp.h"
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#define D3_STRLEN_SSE 1
#endif

template <class M> void d3_strlen(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    uint32_t p = s;
#ifdef D3_STRLEN_SSE
    uint32_t skip = s & 15;                 // bytes of the first block that are before the string
    p = s & ~15u;
    for (;; p += 16, skip = 0) {            // whole 16-byte blocks: never across a page
        __m128i v;
        M::rd(p, &v, 16);
        const unsigned zero = (unsigned)_mm_movemask_epi8(_mm_cmpeq_epi8(v, _mm_setzero_si128())) >> skip;
        if (zero) {
            p += skip + (uint32_t)__builtin_ctz(zero);
            break;
        }
    }
#else
    while (p & 7) {
        if (!M::r8(p)) {
            ctx->gpr[3] = p - s;
            return;
        }
        p++;
    }
    for (;; p += 8) {                       // aligned 8-byte words, as the original reads them
        uint64_t w;
        M::rd(p, &w, 8);
        if ((w - 0x0101010101010101ull) & ~w & 0x8080808080808080ull) break;
    }
    while (M::r8(p)) p++;
#endif
    ctx->gpr[3] = p - s;
}
template void d3_strlen<MemDirect>(ppu_context*);
template void d3_strlen<MemOverlay>(ppu_context*);
