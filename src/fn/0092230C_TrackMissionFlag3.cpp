// D3FN 0092230C TrackMissionFlag3 ret=r3 state=wip
// USqex03MatineeInterpTrack_RtpeBasePosture slot 0x3E0: 1 when its class data's (0x438) current mission (index 0x40
// into 0x148 -> 0x218, 256-byte entries) has its byte at 3 set; else 0, also without class data.
#include "cpu/decomp.h"

template <class M> void d3_TrackMissionFlag3(ppu_context* ctx)
{
    const uint32_t m = M::r32((uint32_t)ctx->gpr[3] + 0x438);
    ctx->gpr[3] = m && M::r8(M::r32(M::r32(m + 0x148) + 0x218) + (M::r32(m + 0x40) << 8) + 3) ? 1 : 0;
}
template void d3_TrackMissionFlag3<MemDirect>(ppu_context*);
template void d3_TrackMissionFlag3<MemOverlay>(ppu_context*);
