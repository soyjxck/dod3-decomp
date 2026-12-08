// D3FN 010BA72C SubtractOffsetsAndUpdate ret=none depth=2 state=wip
// (slot 0x2C of vtable 01677108) (object, other): unless bit 30 of other's 0x14 is set, other's component (0x10) has
// the object's two vectors subtracted from its own: 0x98..0xA4 less the object's 0xC0..0xCC, 0xA8..0xB4 less its
// 0x2C8..0x2D4 (PPC NaN steps); then 006AF9F4 (component).
#include "d3/ppc_fp.h"

template <class M> void d3_SubtractOffsetsAndUpdate(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], other = (uint32_t)ctx->gpr[4];
    if (M::r32(other + 0x14) >> 30 & 1) return;
    const uint32_t c = M::r32(other + 0x10);
    float v[8];
    for (uint32_t k = 0; k < 8; k++) v[k] = d3_rf<M>(c + 0x98 + 4 * k);
    for (uint32_t k = 0; k < 4; k++) d3_wf<M>(c + 0x98 + 4 * k, fp::Ppc::sub(v[k], d3_rf<M>(s + 0xC0 + 4 * k)));
    for (uint32_t k = 0; k < 4; k++) d3_wf<M>(c + 0xA8 + 4 * k, fp::Ppc::sub(v[4 + k], d3_rf<M>(s + 0x2C8 + 4 * k)));
    const uint32_t f = M::r32(c + 0x34) | 0x2000;   // 006AF9F4 inlined: three instructions
    M::w32(c + 0x34, f);
    ctx->gpr[3] = c;
    ctx->gpr[4] = f;
}
template void d3_SubtractOffsetsAndUpdate<MemDirect>(ppu_context*);
template void d3_SubtractOffsetsAndUpdate<MemOverlay>(ppu_context*);
