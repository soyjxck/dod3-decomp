// D3FN 002DF2A4 ActorMarkFromOther ret=none state=wip
// AActor slot 0xC4 (225 classes) (actor, other): flag 0x400 of the actor's 0xAC set when there is another object and
// its flags (the 64-bit word at 0x48) have 0x20.
#include "cpu/decomp.h"

template <class M> void d3_ActorMarkFromOther(ppu_context* ctx)
{
    const uint32_t a = (uint32_t)ctx->gpr[3], o = (uint32_t)ctx->gpr[4];
    if (o && (M::r32(o + 0x4C) & 0x20)) M::w32(a + 0xAC, M::r32(a + 0xAC) | 0x400);
}
template void d3_ActorMarkFromOther<MemDirect>(ppu_context*);
template void d3_ActorMarkFromOther<MemOverlay>(ppu_context*);
