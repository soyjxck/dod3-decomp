// D3FN 00934328 PawnBlinkStep ret=none unused=f1
// (pawn) (1 caller): a three-state timer on the pawn's face object (0x227C), skipped without one or while the byte at
// 0x21C4 is 1; constants at 00934318 { k0, k1, k2, k3 }, state byte 0x2284, timer 0x2280, the object's weight 0x58.
//   0: the timer counts down by the time step (0x51C); at or below k1 it is cleared and the state becomes 1.
//   1: the weight rises by k2; at or above k0 it is set to 1 and the state becomes 2.
//   2: the weight falls by k2; at or below k1 (with the object read again) it is cleared, the state becomes 0 and the
//      timer is set to k3 * (1 + a random fraction): the game's generator at 019BD6A0 (x * 0x0BB38435 + 0x3619636B),
//      its low 23 bits as a float in [1, 2), less its whole part.
// Steps with the PPC's NaN rules.
#include "d3/ppc_fp.h"
#include <string.h>

template <class M> void d3_PawnBlinkStep(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    uint32_t o = M::r32(p + 0x227C);
    const float dt = d3_rf<M>(p + 0x51C);
    if (!o || M::r8(p + 0x21C4) == 1) return;
    const uint32_t k = 0x00934318;
    switch (M::r8(p + 0x2284)) {
    case 0: {
        const float t = fp::Ppc::sub(d3_rf<M>(p + 0x2280), dt);
        d3_wf<M>(p + 0x2280, t);
        if (t > d3_rf<M>(k + 4)) return;
        M::w32(p + 0x2280, 0);
        M::w8(p + 0x2284, 1);
        return;
    }
    case 1: {
        const float k0 = d3_rf<M>(k);
        d3_wf<M>(o + 0x58, fp::Ppc::add(d3_rf<M>(o + 0x58), d3_rf<M>(k + 8)));
        o = M::r32(p + 0x227C);
        if (d3_rf<M>(o + 0x58) < k0) return;
        M::w32(o + 0x58, 0x3F800000u);
        M::w8(p + 0x2284, 2);
        return;
    }
    case 2: {
        d3_wf<M>(o + 0x58, fp::Ppc::sub(d3_rf<M>(o + 0x58), d3_rf<M>(k + 8)));
        const float k1 = d3_rf<M>(k + 4);
        o = M::r32(p + 0x227C);
        if (d3_rf<M>(o + 0x58) > k1 || !o) return;
        M::w32(o + 0x58, 0);
        const uint32_t seed = M::r32(0x019BD6A0) * 0x0BB38435u + 0x3619636Bu;
        const uint32_t bits = (seed & 0x007FFFFFu) | 0x3F800000u;
        M::w32(0x019BD6A0, seed);
        float f;
        memcpy(&f, &bits, 4);
        const float k3 = d3_rf<M>(k + 0xC);
        M::w8(p + 0x2284, 0);
        const float frac = f - (float)(double)(int64_t)f;
        d3_wf<M>(p + 0x2280, fp::Ppc::madd(frac, k3, k3));
        return;
    }
    default:
        return;
    }
}
template void d3_PawnBlinkStep<MemDirect>(ppu_context*);
template void d3_PawnBlinkStep<MemOverlay>(ppu_context*);
