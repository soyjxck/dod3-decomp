// D3FN 0020A788 SetScalarParameter ret=r3,f1 depth=3
// A material instance's scalar parameter set by name: (instance, name, value). Nothing happens when it has the value
// already; else it is stored and the render thread told (00F21610). A new name is left to the lifted body.
#include "d3/gcm.h"

D3_LIFTED_DECL(0020A788);

template <class M> void d3_SetScalarParameter(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t raw = __builtin_bswap64(ctx->gpr[4]);
    uint32_t at = M::r32(self + 0x22C);
    for (int32_t n = (int32_t)M::r32(self + 0x230); n > 0; n--, at += 28) {
        uint64_t v;
        M::rd(at, &v, 8);
        if (v != raw) continue;
        const double value = ctx->fpr[1];
        // As the original leaves them: f1 the value held before (and so into 00F21610), r3 the entry's offset (index * 28)
        // when nothing changes, else 00F21610's r3.
        ctx->fpr[1] = (double)d3_rf<M>(at + 8);
        if ((double)d3_rf<M>(at + 8) == value) ctx->gpr[3] = at - M::r32(self + 0x22C);
        if ((double)d3_rf<M>(at + 8) == value) return;
        d3_wf<M>(at + 8, (float)value);
        ctx->gpr[4] = at;
        ctx->gpr[1] -= 0xB0;
        D3_CALL(M, ctx, 00F21610);
        ctx->gpr[1] += 0xB0;
        return;
    }
    D3_LIFTED(M, ctx, 0020A788);
}
template void d3_SetScalarParameter<MemDirect>(ppu_context*);
template void d3_SetScalarParameter<MemOverlay>(ppu_context*);
