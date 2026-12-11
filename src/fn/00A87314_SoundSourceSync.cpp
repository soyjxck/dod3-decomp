// D3FN 00A87314 SoundSourceSync ret=r3 depth=2
// vt_01767DC8 slot 0xC (source): with a wave instance (8) and neither 0x10 nor 0x44 set, the voice at 0x34 gets
// 00E68318 (volume: the instance's 0xC times 0x10, fmuls), 00E68818 (pitch: its 0x64), each with a cleared word in
// the frame at 0x80, and 00E685D4 (its location 0x74..0x7C and 1 as a 4-float vector in the frame at 0x70).
// r3 is left with the source (no instance), the nonzero 0x10 or 0x44 word, or what 00E685D4 left, as the original
// leaves them (a virtual slot: its callers are not all known).
// D3ALSO 00E68318 00E68818 00E685D4
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_SoundSourceSync(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t w = M::r32(s + 8);
    if (!w) return;
    if (const uint32_t b = M::r32(s + 0x10)) {
        ctx->gpr[3] = b;
        return;
    }
    if (const uint32_t b = M::r32(s + 0x44)) {
        ctx->gpr[3] = b;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xB0);
    ctx->gpr[1] = fr;
    const double pitch = (double)d3_rf<M>(w + 0x64);
    M::w32(fr + 0x80, 0);
    ctx->gpr[3] = s + 0x34;
    ctx->gpr[4] = w;
    ctx->gpr[5] = fr + 0x80;
    ctx->fpr[1] = ppud::muls((double)d3_rf<M>(w + 0xC), (double)d3_rf<M>(w + 0x10));
    D3_CALL(M, ctx, 00E68318);
    M::w32(fr + 0x80, 0);
    ctx->gpr[3] = s + 0x34;
    ctx->gpr[5] = fr + 0x80;
    ctx->fpr[1] = pitch;
    D3_CALL(M, ctx, 00E68818);
    const uint32_t w2 = M::r32(s + 8);
    for (uint32_t k = 0; k < 12; k += 4) {
        uint32_t f = M::r32(w2 + 0x74 + k);
        if ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) f |= 0x00400000u;   // through the FPU
        M::w32(fr + 0x70 + k, f);
    }
    M::w32(fr + 0x7C, 0x3F800000u);
    ctx->gpr[3] = s + 0x34;
    ctx->gpr[4] = fr + 0x70;
    ctx->gpr[5] = w2;
    ctx->gpr[6] = 0x3F800000u;
    D3_CALL(M, ctx, 00E685D4);
    ctx->gpr[1] = sp;
}
template void d3_SoundSourceSync<MemDirect>(ppu_context*);
template void d3_SoundSourceSync<MemOverlay>(ppu_context*);
