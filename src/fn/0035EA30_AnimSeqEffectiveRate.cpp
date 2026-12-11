// D3FN 0035EA30 AnimSeqEffectiveRate ret=r3,f1 depth=2
// UAnimNodeSequence slot 0x1D8: its rate (0xBC) times the skeletal component's (0x3C) play rate (0x240, read even
// without a component, as the original reads it), times the sequence's (0xD0) rate (0x70) when there is one, times the
// rate scale (0x1C) of the entry named by 0xDC in the animation set 00FF4620 finds through the component's 0x1F0
// (36-byte entries at 0xD0, count 0xD4, name at 20). Each product as the lifted fmuls computes it. r3 is left as the
// original leaves it: the component without a name or component, 00FF4620's result when no entry matches, else the
// matching entry's address.
// D3ALSO 00FF4620
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_AnimSeqEffectiveRate(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t comp = M::r32(s + 0x3C), seq = M::r32(s + 0xD0);
    double r = muls((double)d3_rf<M>(s + 0xBC), (double)d3_rf<M>(comp + 0x240));
    if (seq) r = muls(r, (double)d3_rf<M>(seq + 0x70));
    const uint64_t name = M::r64(s + 0xDC);
    ctx->gpr[3] = comp;
    if (name && comp) {
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = M::r32(comp + 0x1F0);
        ctx->gpr[4] = name;
        D3_CALL(M, ctx, 00FF4620);
        ctx->gpr[1] = sp;
        const uint32_t set = (uint32_t)ctx->gpr[3];
        const uint64_t key = M::r64(s + 0xDC);
        if (set && key) {
            const int32_t n = (int32_t)M::r32(set + 0xD4);
            const uint32_t e = M::r32(set + 0xD0);
            for (int32_t i = 0; i < n; i++)
                if (M::r64(e + (uint32_t)i * 36u + 20) == key) {
                    r = muls(r, (double)d3_rf<M>(e + (uint32_t)i * 36u + 0x1C));
                    ctx->gpr[3] = e + (uint32_t)i * 36u;
                    break;
                }
        }
    }
    ctx->fpr[1] = r;
}
template void d3_AnimSeqEffectiveRate<MemDirect>(ppu_context*);
template void d3_AnimSeqEffectiveRate<MemOverlay>(ppu_context*);
