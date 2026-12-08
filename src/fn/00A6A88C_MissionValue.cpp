// D3FN 00A6A88C MissionValue ret=r3 state=wip
// USqex03MissionManager slot 0x19C (manager, index): the signed word `index` (0..5, and below the count at 0x1C8) of
// the array at 0x1C4; else 0.
#include "cpu/decomp.h"

template <class M> void d3_MissionValue(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t i = (int32_t)ctx->gpr[4];
    ctx->gpr[3] = i < 0 || i > 5 || !(i < (int32_t)M::r32(s + 0x1C8)) ? 0
                  : (uint64_t)(int64_t)(int32_t)M::r32(M::r32(s + 0x1C4) + (uint32_t)i * 4u);
}
template void d3_MissionValue<MemDirect>(ppu_context*);
template void d3_MissionValue<MemOverlay>(ppu_context*);
