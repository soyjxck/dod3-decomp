// D3FN 0141A690 NotifyGroupItems ret=r3 depth=2
// (slot 0x8 of vtable 016FBF40) (object, group): each item of the group's 72-byte record (items at 0x40, while the
// index is below 8 less 0x30, both read again each time) gets its slot 0x8 called with (item, group). A virtual slot,
// so r3 is handed back as the original leaves it: the last 8 less 0x30, as subf does it on the zero-extended words.
#include "cpu/decomp.h"

template <class M> void d3_NotifyGroupItems(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], g = (uint32_t)ctx->gpr[4];
    const uint32_t e = s + g * 72u;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    for (int32_t i = 0;; i++) {
        const uint32_t a = M::r32(e + 8), b = M::r32(e + 0x30);
        if (!(i < (int32_t)(a - b))) {
            ctx->gpr[3] = (uint64_t)a - (uint64_t)b;
            break;
        }
        const uint32_t it = M::r32(M::r32(e + 0x40) + (uint32_t)i * 4u);
        const uint32_t code = M::r32(M::r32(M::r32(it) + 8));
        ctx->gpr[3] = it;
        ctx->gpr[4] = g;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_NotifyGroupItems<MemDirect>(ppu_context*);
template void d3_NotifyGroupItems<MemOverlay>(ppu_context*);
