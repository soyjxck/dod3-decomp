// D3FN 001B4968 LightEnvDetachLists ret=none unused=r3 depth=2
// (light environment's state) (2 callers, one UDynamicLightEnvironmentComponent slot 0x28): with an owner (0) whose
// 0x4C is set, each entry of the word arrays at 0x5E0 (count 0x5E4) and then 0x5EC (count 0x5F0) handed to 004D01D4
// (owner's 0x4C, entry), each array emptied after its pass (count 0; with a max, max 0 and the data freed through
// APP_REALLOC).
// D3ALSO 004D01D4 0001028C
#include "cpu/decomp.h"

template <class M> void d3_LightEnvDetachLists(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    for (uint32_t a = s + 0x5E0; a <= s + 0x5EC; a += 0xC) {
        if (M::r32(s) && M::r32(M::r32(s) + 0x4C))
            for (int32_t i = 0; i < (int32_t)M::r32(a + 4); i++) {
                const uint32_t e = M::r32(M::r32(a) + (uint32_t)i * 4u);
                ctx->gpr[3] = M::r32(M::r32(s) + 0x4C);
                ctx->gpr[4] = e;
                D3_CALL(M, ctx, 004D01D4);
            }
        M::w32(a + 4, 0);
        if (M::r32(a + 8)) {
            const uint32_t d = M::r32(a);
            M::w32(a + 8, 0);
            if (d) {
                ctx->gpr[3] = d;
                ctx->gpr[4] = 0;
                ctx->gpr[5] = 8;
                D3_CALL(M, ctx, 0001028C);
                M::w32(a, (uint32_t)ctx->gpr[3]);
            }
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_LightEnvDetachLists<MemDirect>(ppu_context*);
template void d3_LightEnvDetachLists<MemOverlay>(ppu_context*);
