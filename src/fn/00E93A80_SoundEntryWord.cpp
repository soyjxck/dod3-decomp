// D3FN 00E93A80 SoundEntryWord ret=r3 state=wip
// (table, offset): the word at the table's start for offset 0, else the second word of the entry at the offset in the
// table's data (its word at 0xC).
#include "cpu/decomp.h"

template <class M> void d3_SoundEntryWord(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], off = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = off ? M::r32(off + M::r32(self + 0xC) + 4) : M::r32(self);
}
template void d3_SoundEntryWord<MemDirect>(ppu_context*);
template void d3_SoundEntryWord<MemOverlay>(ppu_context*);
