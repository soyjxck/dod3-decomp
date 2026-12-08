// D3FN 00A20528 CurrentEntryRecord ret=r3 depth=2 state=wip
// (object, index) (3 callers): through its slot 0x4DC, a holder whose current entry (the array 0x2DC4 at the index
// 0x2DE0, valid while below the count 0x2DC8) has records (count 0x1E0 above 0): the address of record `index`
// (84 bytes each, from 0x1DC); 0 at every failed step.
#include "cpu/decomp.h"

template <class M> void d3_CurrentEntryRecord(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], idx = (uint32_t)ctx->gpr[4];
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x4DC));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    const uint32_t h = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = 0;
    if (!h) return;
    const int32_t at = (int32_t)M::r32(h + 0x2DE0);
    if (!((int32_t)M::r32(h + 0x2DC8) > at)) return;
    const uint32_t e = M::r32(M::r32(h + 0x2DC4) + (uint32_t)at * 4u);
    if (!e || !((int32_t)M::r32(e + 0x1E0) > 0)) return;
    ctx->gpr[3] = (uint32_t)(M::r32(e + 0x1DC) + idx * 84u);
}
template void d3_CurrentEntryRecord<MemDirect>(ppu_context*);
template void d3_CurrentEntryRecord<MemOverlay>(ppu_context*);
