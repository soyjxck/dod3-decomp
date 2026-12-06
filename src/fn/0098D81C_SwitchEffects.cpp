// D3FN 0098D81C SwitchEffects ret=none unused=r3 depth=3
// The 65 effects of a pawn (flags at + 0x2288, 20 bytes apart) are switched on or off.
#include "d3/pawn_status.h"
// D3ALSO 002DE7E4 000D0160
template <class M> void d3_SwitchEffects(ppu_context* ctx)
{
    d3pawn::switch_effects<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5]);
}
template void d3_SwitchEffects<MemDirect>(ppu_context*);
template void d3_SwitchEffects<MemOverlay>(ppu_context*);
