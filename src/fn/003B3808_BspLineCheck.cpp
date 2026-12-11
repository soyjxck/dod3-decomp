// D3FN 003B3808 BspLineCheck ret=r3,f1 depth=1
// UWorld::BSPLineCheck: a line or a box against the BSP of every level. The levels of this game have none (no nodes):
// then nothing is hit and nothing written. A call with any node goes to the lifted body.
#include "d3/gcm.h"
D3_LIFTED_DECL(003B3808);

template <class M> void d3_BspLineCheck(ppu_context* ctx)
{
    const uint32_t world = (uint32_t)ctx->gpr[3];
    const int32_t n = (int32_t)M::r32(world + 0x48);
    const uint32_t levels = M::r32(world + 0x44);
    if constexpr (!M::overlay) {                  // three dependent loads a level, none of them in the cache as a rule
        for (int32_t i = 0; i < n; i++) __builtin_prefetch(vm_base + M::r32(levels + (uint32_t)i * 4) + 0x90);
        for (int32_t i = 0; i < n; i++) __builtin_prefetch(vm_base + M::r32(M::r32(levels + (uint32_t)i * 4) + 0x90) + 0x44);
    }
    for (int32_t i = 0; i < n; i++) {
        const uint32_t model = M::r32(M::r32(levels + (uint32_t)i * 4) + 0x90);
        if (__builtin_expect(M::r32(model + 0x44) != 0, 0)) return D3_LIFTED(M, ctx, 003B3808);
    }
    // f1 as the original leaves it: the hit's time, still its start value (the float at 00089B94), when there was a level.
    if (n > 0) ctx->fpr[1] = (double)d3_rf<M>(0x00089B94);
    ctx->gpr[3] = 1;
}
template void d3_BspLineCheck<MemDirect>(ppu_context*);
template void d3_BspLineCheck<MemOverlay>(ppu_context*);
