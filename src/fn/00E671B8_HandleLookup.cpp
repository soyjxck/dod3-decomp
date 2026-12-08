// D3FN 00E671B8 HandleLookup ret=r3 depth=2 state=wip
// (handle) (36 callers): for a non-negative handle, the slot (handle & 0x1FF) of the table at 01AD2740 (stride
// 01AD2744) when it belongs to the pool at 01AD2770 (00E93B6C, inlined: the slot's word at the pool's 0xC + 8 is the
// pool) and the slot's virtual 0x144 (slot, handle) says so, else 0.
#include "cpu/decomp.h"

template <class M> void d3_HandleLookup(ppu_context* ctx)
{
    const uint32_t h = (uint32_t)ctx->gpr[3];
    if ((int32_t)h < 0) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t e = M::r32(0x01AD2740) + M::r32(0x01AD2744) * (h & 0x1FF);
    const uint32_t off = M::r32(0x01AD2770 + 0xC), owner = M::r32(e + off + 8);
    ctx->gpr[5] = off;
    ctx->gpr[4] = owner;
    if (owner != 0x01AD2770) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    const uint32_t code = M::r32(M::r32(M::r32(e) + 0x144));
    ctx->gpr[3] = e;
    ctx->gpr[4] = h;
    ctx->gpr[5] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (int32_t)ctx->gpr[3] ? e : 0;
}
template void d3_HandleLookup<MemDirect>(ppu_context*);
template void d3_HandleLookup<MemOverlay>(ppu_context*);
