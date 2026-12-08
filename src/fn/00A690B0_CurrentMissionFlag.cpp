// D3FN 00A690B0 CurrentMissionFlag ret=r3 state=wip
// USqex03MissionManager slot 0x158: 1 when the current mission's (index 0x40; 256-byte entries at the table 0x148's
// 0x218) byte at 2 is set, else 0.
#include "cpu/decomp.h"

template <class M> void d3_CurrentMissionFlag(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = M::r8(M::r32(M::r32(s + 0x148) + 0x218) + (M::r32(s + 0x40) << 8) + 2) ? 1 : 0;
}
template void d3_CurrentMissionFlag<MemDirect>(ppu_context*);
template void d3_CurrentMissionFlag<MemOverlay>(ppu_context*);
