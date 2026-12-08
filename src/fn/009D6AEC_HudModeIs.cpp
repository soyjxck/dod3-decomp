// D3FN 009D6AEC HudModeIs ret=r3 state=wip
// USqex03GameHUDBase slot 0x12C (hud, mode): 1 when the byte at 0xB0 is the given mode (its low byte), else 0.
#include "cpu/decomp.h"

template <class M> void d3_HudModeIs(ppu_context* ctx)
{
    ctx->gpr[3] = M::r8((uint32_t)ctx->gpr[3] + 0xB0) == ((uint32_t)ctx->gpr[4] & 0xFF) ? 1 : 0;
}
template void d3_HudModeIs<MemDirect>(ppu_context*);
template void d3_HudModeIs<MemOverlay>(ppu_context*);
