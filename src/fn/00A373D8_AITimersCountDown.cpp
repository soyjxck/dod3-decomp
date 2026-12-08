// D3FN 00A373D8 AITimersCountDown ret=none state=wip
// ASqex03AIManager slot 0x3AC (manager, f1 = time step): each 8-byte entry (0x1F4, count 0x1F8, both read each time)
// without its top bit and with a timer (4) above the constant at 0008B6F0 (0) counts down by the step; reaching 0
// or below, it is set to 0. PPC NaN steps.
#include "d3/ppc_fp.h"

template <class M> void d3_AITimersCountDown(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const float z = d3_rf<M>(0x0008B6F0), dt = (float)ctx->fpr[1];
    for (int32_t i = 0; i < (int32_t)M::r32(s + 0x1F8); i++) {
        uint32_t e = M::r32(s + 0x1F4) + (uint32_t)i * 8u;
        if (M::r32(e) >> 31) continue;
        const float t = d3_rf<M>(e + 4);
        if (t < z || t == z) continue;
        d3_wf<M>(e + 4, fp::Ppc::sub(t, dt));
        e = M::r32(s + 0x1F4) + (uint32_t)i * 8u;
        const float u = d3_rf<M>(e + 4);
        if (u > z || u == z) continue;
        M::w32(e + 4, 0);
    }
}
template void d3_AITimersCountDown<MemDirect>(ppu_context*);
template void d3_AITimersCountDown<MemOverlay>(ppu_context*);
