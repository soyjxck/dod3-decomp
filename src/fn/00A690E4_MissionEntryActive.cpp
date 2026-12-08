// D3FN 00A690E4 MissionEntryActive ret=r3 state=wip
// USqex03MissionManager slot 0x15C: 1 when the word 0xD0 of entry 0x40 (256 bytes each) of 0x148 -> 0x218 is not
// negative, else 0.
#include "cpu/decomp.h"

template <class M> void d3_MissionEntryActive(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3];
    const uint32_t e = M::r32(M::r32(m + 0x148) + 0x218) + (M::r32(m + 0x40) << 8);
    ctx->gpr[3] = (int32_t)M::r32(e + 0xD0) >= 0 ? 1 : 0;
}
template void d3_MissionEntryActive<MemDirect>(ppu_context*);
template void d3_MissionEntryActive<MemOverlay>(ppu_context*);
