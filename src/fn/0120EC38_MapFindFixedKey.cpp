// D3FN 0120EC38 MapFindFixedKey ret=none state=wip
// (out, map): *out = the value of the map's pair whose key is 01A22E34 (a TMap: 16-byte pairs { key, value, next, - }
// at 0, hash heads at 0x34 or inline at 0x30, hash size 0x38, the key's hash its own bits). As in the original, a
// missing key reads the word at guest address 0.
#include "cpu/decomp.h"

template <class M> void d3_MapFindFixedKey(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[4], pairs = M::r32(m);
    const uint32_t key = 0x01A22E34;
    const uint32_t size = M::r32(m + 0x38);
    uint32_t found = 0xFFFFFFFFu;
    if (size) {
        uint32_t heads = M::r32(m + 0x34);
        if (!heads) heads = m + 0x30;
        for (uint32_t i = M::r32(heads + ((key & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
            const uint32_t e = pairs + (i << 4);
            if (M::r32(e) == key) {
                found = i;
                break;
            }
            i = M::r32(e + 8);
        }
    }
    uint32_t at = 0;
    if (found != 0xFFFFFFFFu) {
        const uint64_t e = (uint64_t)pairs + ((uint64_t)found << 4);
        if ((uint32_t)e) at = (uint32_t)(e + 4);
    }
    M::w32((uint32_t)ctx->gpr[3], M::r32(at));
}
template void d3_MapFindFixedKey<MemDirect>(ppu_context*);
template void d3_MapFindFixedKey<MemOverlay>(ppu_context*);
