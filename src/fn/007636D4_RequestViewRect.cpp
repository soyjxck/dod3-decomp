// D3FN 007636D4 RequestViewRect ret=none depth=2 state=wip
// (object, &rect, arg) (3 callers): 008B3818 (its 0x160, arg, a frame block { 0, the rect's four words, 0 } the callee
// reads), then 0x18 cleared.
// D3ALSO 008B3818
#include "cpu/decomp.h"

template <class M> void d3_RequestViewRect(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], rc = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xA0), blk = fr + 0x70;
    M::w32(blk, 0);
    M::move(blk + 4, rc, 16);
    M::w32(blk + 0x14, 0);
    ctx->gpr[1] = fr;
    ctx->gpr[3] = M::r32(s + 0x160);
    ctx->gpr[4] = ctx->gpr[5];
    ctx->gpr[5] = blk;
    ctx->gpr[6] = blk;
    ctx->gpr[7] = M::r32(rc + 0xC);
    D3_CALL(M, ctx, 008B3818);
    ctx->gpr[1] = sp;
    M::w32(s + 0x18, 0);
}
template void d3_RequestViewRect<MemDirect>(ppu_context*);
template void d3_RequestViewRect<MemOverlay>(ppu_context*);
