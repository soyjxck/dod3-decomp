// D3FN 009E6ACC ClearEntryFlag ret=none state=wip
// (slot 0x158 of vtable 0173DE30) (object, key): in its 24-byte entries (0xC8, count 0xCC) the first whose key (0) is
// `key` has the top bit of its word at 0x14 cleared. r3 left as the original leaves it (the entry reached).
#include "cpu/decomp.h"

template <class M> void d3_ClearEntryFlag(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    const int32_t n = (int32_t)M::r32(s + 0xCC);
    const uint32_t data = M::r32(s + 0xC8);
    int32_t i = 0;
    for (; i < n; i++) {
        const uint32_t e = data + (uint32_t)i * 24u;
        if (M::r32(e) == key) {
            M::w32(e + 0x14, M::r32(e + 0x14) & 0x7FFFFFFFu);
            break;
        }
    }
    ctx->gpr[3] = (uint64_t)data + (uint64_t)(n > 0 ? i : 0) * 24u;
}
template void d3_ClearEntryFlag<MemDirect>(ppu_context*);
template void d3_ClearEntryFlag<MemOverlay>(ppu_context*);
