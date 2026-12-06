// D3FN 00A2BCA8 TickCounters ret=none unused=r3,f1 depth=3
// A controller's two counters go on (one down, one up), and its own list of timers (8 bytes each, the time second)
// goes down to 0.
// D3ALSO 00A63C70 00A63E20 00EF9200 00049D20 000C4800 00018EF0 007BE648 009DCB94 00A63E84 0014E260 0014E26C
#include "d3/util_counter.h"

template <class M> void d3_TickCounters(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    d3ctr::tick_virtual<M>(ctx, M::r32(self + 0x444), d3_rf<M>(self + 0x43C));
    d3ctr::tick_virtual<M>(ctx, M::r32(self + 0x448), -(double)d3_rf<M>(self + 0x43C));
    ctx->gpr[1] = sp;
    const float zero = d3_rf<M>(d3ctr::kZero);
    const int32_t n = (int32_t)M::r32(self + 0x468);
    if (n <= 0) return;
    const uint32_t list = M::r32(self + 0x464);
    const float dt = d3_rf<M>(self + 0x43C);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t at = list + (uint32_t)i * 8 + 4;
        const float left = d3_rf<M>(at) - dt;
        if (!(left >= zero)) M::w32(at, 0);
        else d3_wf<M>(at, left);
    }
}
template void d3_TickCounters<MemDirect>(ppu_context*);
template void d3_TickCounters<MemOverlay>(ppu_context*);
