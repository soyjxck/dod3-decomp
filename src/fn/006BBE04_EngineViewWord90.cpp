// D3FN 006BBE04 EngineViewWord90 ret=r3 state=wip
// The word at 0x90 of the engine's (01999164) 0x4C0 -> 0x5C, or 0 where a link is missing.
#include "cpu/decomp.h"

template <class M> void d3_EngineViewWord90(ppu_context* ctx)
{
    uint32_t p = M::r32(0x01999164);
    if (p) p = M::r32(p + 0x4C0);
    if (p) p = M::r32(p + 0x5C);
    ctx->gpr[3] = p ? M::r32(p + 0x90) : 0;
}
template void d3_EngineViewWord90<MemDirect>(ppu_context*);
template void d3_EngineViewWord90<MemOverlay>(ppu_context*);
