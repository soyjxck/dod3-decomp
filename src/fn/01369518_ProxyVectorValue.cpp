// D3FN 01369518 ProxyVectorValue ret=r3,f1 depth=2
// vt_016D0278 slot 0x4, a material render proxy's GetVectorValue (proxy, name, &out, context): for the five names at
// 013694F0 the proxy's own vectors (0x5C, 0x6C, 0x7C, 0x8C, 0x9C; floats through the FPU: a signalling NaN comes out
// quiet) and 1; else the parent's (0x58) answer, or 0 without one. A virtual slot, so f1 is handed back as the
// original leaves it: the vector's last float (as a double) on a match, the parent's f1 after its call, untouched
// without a parent.
#include "cpu/decomp.h"

template <class M> void d3_ProxyVectorValue(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5];
    const uint64_t name = ctx->gpr[4];
    for (uint32_t k = 0; k < 5; k++) {
        if (name != M::r64(0x013694F0 + k * 8u)) continue;
        const uint32_t from = p + 0x5C + k * 16u;
        float last = 0.0f;
        for (uint32_t j = 0; j < 16; j += 4) {
            uint32_t f = M::r32(from + j);
            memcpy(&last, &f, 4);
            if ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) f |= 0x00400000u;
            M::w32(out + j, f);
        }
        ctx->fpr[1] = (double)last;
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t parent = M::r32(p + 0x58);
    if (!parent) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = parent;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(parent) + 4)));
    ctx->gpr[1] = sp;
}
template void d3_ProxyVectorValue<MemDirect>(ppu_context*);
template void d3_ProxyVectorValue<MemOverlay>(ppu_context*);
