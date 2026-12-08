// D3FN 0062AF38 InitDrawRecord ret=none state=wip
// (record, a, b, c, d, f1..f4, then six stack arguments) (11 callers): a and b to 0xC and 0x10, c's two words to 0x18
// and 0x1C, d (64 bits) to 0x20, f1..f3 to 0x28..0x30 and f4 to 0x4C, the low words of the caller's argument slots
// at 0x74, 0x7C, 0x84, 0x8C, 0x94 and 0xA4 to 0x34..0x48, and the first three words zero.
#include "cpu/decomp.h"

template <class M> void d3_InitDrawRecord(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], sp = (uint32_t)ctx->gpr[1];
    const uint64_t c = ctx->gpr[6];
    M::w32(o + 0xC, (uint32_t)ctx->gpr[4]);
    M::w32(o + 0x10, (uint32_t)ctx->gpr[5]);
    M::w32(o + 0x18, (uint32_t)(c >> 32));
    static const uint32_t kSlots[6] = { 0x74, 0x7C, 0x84, 0x8C, 0x94, 0xA4 };
    uint32_t v[6];
    for (int k = 0; k < 6; k++) v[k] = M::r32(sp + kSlots[k]);
    M::w32(o, 0);
    M::w32(o + 4, 0);
    M::w32(o + 8, 0);
    M::w32(o + 0x1C, (uint32_t)c);
    M::w64(o + 0x20, ctx->gpr[7]);
    d3_wf<M>(o + 0x28, (float)ctx->fpr[1]);
    d3_wf<M>(o + 0x2C, (float)ctx->fpr[2]);
    d3_wf<M>(o + 0x30, (float)ctx->fpr[3]);
    for (int k = 0; k < 6; k++) M::w32(o + 0x34 + 4 * (uint32_t)k, v[k]);
    d3_wf<M>(o + 0x4C, (float)ctx->fpr[4]);
}
template void d3_InitDrawRecord<MemDirect>(ppu_context*);
template void d3_InitDrawRecord<MemOverlay>(ppu_context*);
