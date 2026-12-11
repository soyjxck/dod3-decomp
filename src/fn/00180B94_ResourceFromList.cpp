// D3FN 00180B94 ResourceFromList ret=r3
// (slot 0x24 of vtable 0163A090) (object, -, list, out, use own): *out = the object's own resource (0x14) when asked
// for and set; else the list's entry at the object's index (8; list data 4, count 8), or 0 when the index is out of
// range (the once-only flag at 019911E4 set then). r3 is left as the original leaves it: the object, unchanged, when
// its own resource was taken; the entry's address (list data + index * 4) when found in the list; else 01990000.
#include "cpu/decomp.h"

template <class M> void d3_ResourceFromList(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[5], out = (uint32_t)ctx->gpr[6];
    if ((uint32_t)ctx->gpr[7]) {
        const uint32_t own = M::r32(s + 0x14);
        if (own) {
            M::w32(out, own);
            return;
        }
    }
    const int32_t i = (int32_t)M::r32(s + 8);
    if (i >= 0 && i < (int32_t)M::r32(list + 8)) {
        const uint32_t at = M::r32(list + 4) + (uint32_t)i * 4u;
        M::w32(out, M::r32(at));
        ctx->gpr[3] = at;
        return;
    }
    if (!M::r32(0x019911E4)) M::w32(0x019911E4, 1);
    M::w32(out, 0);
    ctx->gpr[3] = 0x01990000;
}
template void d3_ResourceFromList<MemDirect>(ppu_context*);
template void d3_ResourceFromList<MemOverlay>(ppu_context*);
