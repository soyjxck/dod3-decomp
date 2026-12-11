// D3FN 0019B808 PickTopInfluences ret=r3 unused=f1
// (source, out ids, out weights, max) (2 callers): from the source's items (pointers at 0, count 4; weights at 0xC), the
// first entry is the first null item's weight (or the constant at 0019B7F4) with id 0; then, up to max (1 when the
// global at 01980270 is 2), the heaviest item whose id (its 0xA8; 0 for null) is not chosen yet is added while its
// weight is at least the constant at 0019B7F8. The weights are then scaled to the constant at 0019B800 over their sum,
// or, when the sum is at most the one at 0019B7FC, the first weight is 1 and the count 1. Returns the count. Counts and
// arrays are read again where the original reads them again; PPC NaN steps.
#include "d3/ppc_fp.h"

template <class M> void d3_PickTopInfluences(ppu_context* ctx)
{
    using P = fp::Ppc;
    const uint32_t src = (uint32_t)ctx->gpr[3], ids = (uint32_t)ctx->gpr[4], ws = (uint32_t)ctx->gpr[5];
    uint32_t max = (uint32_t)ctx->gpr[6];
    const uint32_t k = 0x0019B7F4;
    const auto weight = [&](uint32_t i) { return d3_rf<M>(M::r32(src + 0xC) + i * 4u); };
    const auto id_of = [&](uint32_t it) { return it ? M::r32(it + 0xA8) : 0u; };
    M::w32(ids, 0);
    uint32_t n = M::r32(src + 4), items = M::r32(src);
    float total = d3_rf<M>(k);
    for (uint32_t i = 0; i < n; i++)
        if (!M::r32(items + i * 4u)) {
            total = weight(i);
            break;
        }
    if (M::r32(0x01980270) == 2) max = 1;
    d3_wf<M>(ws, total);
    uint32_t count = 1;
    if (max > 1) {
        const float floor_ = d3_rf<M>(k + 4);
        for (;;) {
            int32_t best = -1;
            for (uint32_t j = 0; j < n; j++) {
                const uint32_t id = id_of(M::r32(items + j * 4u));
                bool taken = false;
                for (uint32_t c = 0; c < count; c++)
                    if (M::r32(ids + c * 4u) == id) {
                        taken = true;
                        break;
                    }
                if (taken) continue;
                if (best == -1 || !(weight((uint32_t)best) > weight(j))) best = (int32_t)j;
            }
            if (best == -1) break;
            const float wb = weight((uint32_t)best);
            if (wb < floor_) break;
            M::w32(ids + count * 4u, id_of(M::r32(items + (uint32_t)best * 4u)));
            total = P::add(wb, total);
            d3_wf<M>(ws + count * 4u, wb);
            count++;
            n = M::r32(src + 4);
            items = M::r32(src);
            if (!(count < max)) break;
        }
    }
    const float lim = d3_rf<M>(k + 8);
    if (total < lim || total == lim) {
        M::w32(ws, 0x3F800000u);
        ctx->gpr[3] = 1;
        return;
    }
    const float inv = P::div(d3_rf<M>(k + 0xC), total);
    for (uint32_t i = 0; i < count; i++) d3_wf<M>(ws + i * 4u, P::mul(d3_rf<M>(ws + i * 4u), inv));
    ctx->gpr[3] = count;
}
template void d3_PickTopInfluences<MemDirect>(ppu_context*);
template void d3_PickTopInfluences<MemOverlay>(ppu_context*);
