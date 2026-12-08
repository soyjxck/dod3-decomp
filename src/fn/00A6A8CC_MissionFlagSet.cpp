// D3FN 00A6A8CC MissionFlagSet ret=r3 state=wip
// USqex03MissionManager slot 0x1A0 (manager, index): 1 when the mission table (0x148: 256-byte entries at 0x218, count
// 0x21C) has entry `index` and that entry's byte at 4 is set; else 0.
#include "cpu/decomp.h"

template <class M> void d3_MissionFlagSet(ppu_context* ctx)
{
    const uint32_t t = M::r32((uint32_t)ctx->gpr[3] + 0x148);
    const int32_t i = (int32_t)ctx->gpr[4];
    ctx->gpr[3] = 0;
    if (!t || i < 0 || !(i < (int32_t)M::r32(t + 0x21C))) return;
    ctx->gpr[3] = M::r8(M::r32(t + 0x218) + ((uint32_t)i << 8) + 4) ? 1 : 0;
}
template void d3_MissionFlagSet<MemDirect>(ppu_context*);
template void d3_MissionFlagSet<MemOverlay>(ppu_context*);
