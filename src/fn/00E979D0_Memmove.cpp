// D3FN 00E979D0 Memmove ret=r3 state=wip
// memmove (dst, src, n) (741 callers): the C library's overlap-safe copy (the original copies backwards in 32-, 8-, 4-
// and 1-byte steps when the destination starts inside the source, forwards otherwise, and nothing when they are the
// same); the bytes it leaves are those of any correct memmove, so M::move does it. Returns dst (as 32 bits).
#include "cpu/decomp.h"

template <class M> void d3_Memmove(ppu_context* ctx)
{
    const uint32_t d = (uint32_t)ctx->gpr[3], s = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    if (d != s) M::move(d, s, n);
    ctx->gpr[3] = d;
}
template void d3_Memmove<MemDirect>(ppu_context*);
template void d3_Memmove<MemOverlay>(ppu_context*);
