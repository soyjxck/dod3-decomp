// D3FN 010BF3A4 AddNineVectors ret=r3,v2
// (slot 8 of vtable 016771FC) (object, -, out): each of out's nine aligned four-float vectors gets the object's
// matching one from 720 added (vaddfp: out first, lane by lane). A virtual slot, so it hands back what the original
// leaves: r3 the object + 0x350 (its last vector), v2 the last sum (as stored: big-endian words).
#include "cpu/decomp.h"

template <class M> void d3_AddNineVectors(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5];
    for (uint32_t q = 0; q < 9 * 16; q += 16) {
        const uint32_t d = (out + q) & ~15u, a = (s + 720 + q) & ~15u;
        float r[4];
        for (uint32_t k = 0; k < 4; k++) r[k] = d3_rf<M>(d + 4 * k) + d3_rf<M>(a + 4 * k);
        for (uint32_t k = 0; k < 4; k++) d3_wf<M>(d + 4 * k, r[k]);
        if (q == 8 * 16) {
            uint32_t b[4];
            for (uint32_t k = 0; k < 4; k++) {
                memcpy(&b[k], &r[k], 4);
                b[k] = __builtin_bswap32(b[k]);
            }
            memcpy(&ctx->vr[2], b, 16);
        }
    }
    ctx->gpr[3] += 0x350;
}
template void d3_AddNineVectors<MemDirect>(ppu_context*);
template void d3_AddNineVectors<MemOverlay>(ppu_context*);
