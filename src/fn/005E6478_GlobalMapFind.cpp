// D3FN 005E6478 GlobalMapFind ret=r3 state=wip
// (key) (49 callers): the address of the value (4) of the pair whose key (0) is `key` in the global map at 01A1DA14
// (32-byte pairs, next at 0x18; hash heads at +0x34 or inline at +0x30, size +0x38; the hash is the key itself); 0
// when it is missing.
#include "cpu/decomp.h"

template <class M> void d3_GlobalMapFind(ppu_context* ctx)
{
    const uint32_t key = (uint32_t)ctx->gpr[3], m = 0x01A1DA14;
    const uint32_t pairs = M::r32(m), size = M::r32(m + 0x38);
    ctx->gpr[3] = 0;
    if (!size) return;
    uint32_t heads = M::r32(m + 0x34);
    if (!heads) heads = m + 0x30;
    for (uint32_t i = M::r32(heads + ((key & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = pairs + (i << 5);
        if (M::r32(e) == key) {
            const uint64_t at = (uint64_t)pairs + ((uint64_t)i << 5);
            ctx->gpr[3] = (uint32_t)at ? (uint32_t)(at + 4) : 0;
            return;
        }
        i = M::r32(e + 0x18);
    }
}
template void d3_GlobalMapFind<MemDirect>(ppu_context*);
template void d3_GlobalMapFind<MemOverlay>(ppu_context*);
