// D3FN 009F3468 GroupHasActiveNamed ret=r3 depth=2 state=wip
// (slot 0x16C of vtable 01740FE0) (group, object): 0 without an object or when its name (0xE4) is the one FName
// 0007F0EC makes of 0159F9E0 (in the frame, as the original does); else 1 when a member of the group's list (0xB4,
// count 0xB8) has that name at 0xB8 and the top bit of its 0xD8, else 0.
// D3ALSO 0007F0EC
#include "cpu/decomp.h"

template <class M> void d3_GroupHasActiveNamed(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = 0;
    if (!o) return;
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x90);
    ctx->gpr[1] = fr;
    ctx->gpr[3] = fr + 0x70;
    ctx->gpr[4] = 0x0159F9E0;
    ctx->gpr[5] = 1;
    D3_CALL(M, ctx, 0007F0EC);
    ctx->gpr[1] = sp;
    const uint64_t key = M::r64(o + 0xE4);
    ctx->gpr[3] = 0;
    if (key == M::r64(fr + 0x70)) return;
    const int32_t n = (int32_t)M::r32(s + 0xB8);
    const uint32_t a = M::r32(s + 0xB4);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t m = M::r32(a + (uint32_t)i * 4u);
        if (M::r64(m + 0xB8) == key && (M::r32(m + 0xD8) >> 31)) {
            ctx->gpr[3] = 1;
            return;
        }
    }
}
template void d3_GroupHasActiveNamed<MemDirect>(ppu_context*);
template void d3_GroupHasActiveNamed<MemOverlay>(ppu_context*);
