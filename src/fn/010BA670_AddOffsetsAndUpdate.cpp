// D3FN 010BA670 AddOffsetsAndUpdate ret=none depth=2 state=wip
// (slot 0x30 of vtable 01677108) (object, other): unless bit 0x40000000 of other's 0x14 is set, other's component
// (0x10) gains the object's 0xC0..0xCC at 0x98..0xA4 and its 0x2C8..0x2D4 at 0xA8..0xB4 (fadds), then 006AF9F4
// (component, component, object). The pair of 010BA72C.
// D3ALSO 006AF9F4
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_AddOffsetsAndUpdate(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    if (M::r32(o + 0x14) >> 30 & 1) return;
    const uint32_t c = M::r32(o + 0x10);
    static const uint16_t kFrom[8] = { 0xC0, 0xC4, 0xC8, 0xCC, 0x2C8, 0x2CC, 0x2D0, 0x2D4 };
    for (uint32_t i = 0; i < 8; i++)
        d3_wf<M>(c + 0x98 + i * 4, (float)adds((double)d3_rf<M>(c + 0x98 + i * 4), (double)d3_rf<M>(s + kFrom[i])));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = c;
    ctx->gpr[4] = c;
    ctx->gpr[5] = s;
    D3_CALL(M, ctx, 006AF9F4);
    ctx->gpr[1] = sp;
}
template void d3_AddOffsetsAndUpdate<MemDirect>(ppu_context*);
template void d3_AddOffsetsAndUpdate<MemOverlay>(ppu_context*);
