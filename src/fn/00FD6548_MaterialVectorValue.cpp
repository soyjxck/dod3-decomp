// D3FN 00FD6548 MaterialVectorValue ret=r3,f1 depth=2
// UMaterial slot 0x4, its render proxy's GetVectorValue (proxy, name, &out, context): the name kept in the caller's
// parameter area (entry + 0x38); with the material (0x58)'s slot 0x190 (2) resource whose 0x68 is set, the name
// at 001837C8 gives GEngine's (01999164) vector at 0x5DC (floats through the FPU) and 1, any other 0; else the
// answer of slot 1 of the proxy GEngine's 0xE8 slot 0x174 (0x60, 0x64) gives.
#include "cpu/decomp.h"
#include <string.h>

template <class M> void d3_MaterialVectorValue(ppu_context* ctx)
{
    const uint32_t mp = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5];
    const uint64_t name = ctx->gpr[4], cx = ctx->gpr[6];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(entry - 0xA0);
    M::w64(fr + 0xD8, name);
    ctx->gpr[1] = fr;
    const uint32_t m = M::r32(mp + 0x58);
    uint32_t code = M::r32(M::r32(M::r32(m) + 0x190));
    ctx->gpr[3] = m;
    ctx->gpr[4] = 2;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    const uint32_t r = (uint32_t)ctx->gpr[3];
    if (r && M::r32(r + 0x68)) {
        ctx->gpr[1] = entry;
        if (name != M::r64(0x001837C8)) {
            ctx->gpr[3] = 0;
            return;
        }
        const uint32_t g = M::r32(0x01999164);
        uint32_t last = 0;
        for (uint32_t k = 0; k < 16; k += 4) {
            uint32_t f = last = M::r32(g + 0x5DC + k);
            if ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) f |= 0x00400000u;
            M::w32(out + k, f);
        }
        ctx->gpr[3] = 1;
        // A virtual slot, so hand back what the original leaves in f1 here: the last float it moved (w). The other
        // paths leave the f1 of the call made last, as the original does.
        float w;
        memcpy(&w, &last, 4);
        ctx->fpr[1] = w;
        return;
    }
    const uint32_t eng = M::r32(M::r32(0x01999164) + 0xE8);
    code = M::r32(M::r32(M::r32(eng) + 0x174));
    ctx->gpr[3] = eng;
    ctx->gpr[4] = M::r32(mp + 0x60);
    ctx->gpr[5] = M::r32(mp + 0x64);
    ctx->gpr[6] = code;
    d3_icall<M>(ctx, code);
    const uint32_t px = (uint32_t)ctx->gpr[3];
    M::w32(fr + 0x38, (uint32_t)(name >> 32));
    M::w32(fr + 0x3C, M::r32(fr + 0xDC));
    ctx->gpr[4] = M::r64(fr + 0x38);
    ctx->gpr[5] = out;
    ctx->gpr[6] = cx;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(px) + 4)));
    ctx->gpr[1] = entry;
}
template void d3_MaterialVectorValue<MemDirect>(ppu_context*);
template void d3_MaterialVectorValue<MemOverlay>(ppu_context*);
