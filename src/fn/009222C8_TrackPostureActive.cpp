// D3FN 009222C8 TrackPostureActive ret=r3 state=wip
// USqex03MatineeInterpTrack_RtpeBasePosture slot 0x3DC: 1 when bit 30 of its flags at 0x47C is set, or its actor
// (0x414) has the top bit of 0xF70; else 0.
#include "cpu/decomp.h"

template <class M> void d3_TrackPostureActive(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (M::r32(s + 0x47C) >> 30 & 1) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint32_t a = M::r32(s + 0x414);
    ctx->gpr[3] = a && M::r32(a + 0xF70) >> 31 ? 1 : 0;
}
template void d3_TrackPostureActive<MemDirect>(ppu_context*);
template void d3_TrackPostureActive<MemOverlay>(ppu_context*);
