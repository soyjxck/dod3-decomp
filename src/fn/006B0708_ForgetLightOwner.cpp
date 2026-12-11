// D3FN 006B0708 ForgetLightOwner ret=none unused=r3
// (key, holder): in the holder's object (0x10), each of the two slots at 0xC4 and 0xB8 that holds the key is cleared,
// and for each the flag 0x2000 is set in the word at 0x34. (The second slot is compared as it was before the first
// was cleared.)
#include "cpu/decomp.h"

template <class M> void d3_ForgetLightOwner(ppu_context* ctx)
{
    const uint32_t key = (uint32_t)ctx->gpr[3];
    const uint32_t o = M::r32((uint32_t)ctx->gpr[4] + 0x10);
    const uint32_t a = M::r32(o + 0xC4), b = M::r32(o + 0xB8);
    if (a == key) {
        M::w32(o + 0xC4, 0);
        M::w32(o + 0x34, M::r32(o + 0x34) | 0x2000);
    }
    if (b == key) {
        M::w32(o + 0xB8, 0);
        M::w32(o + 0x34, M::r32(o + 0x34) | 0x2000);
    }
}
template void d3_ForgetLightOwner<MemDirect>(ppu_context*);
template void d3_ForgetLightOwner<MemOverlay>(ppu_context*);
