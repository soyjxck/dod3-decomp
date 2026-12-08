// D3FN 013613F4 ObjectMapFind ret=r3 state=wip
// (map, object) (1 caller): the address of the value (4) of the pair whose key (0) is `object` in a TMap with 16-byte
// pairs at 0 (next 8), hash heads at 0x34 or inline at 0x30, size 0x38; the hash is the object's own word at 0x118.
// 0 when it is missing.
#include "cpu/decomp.h"

template <class M> void d3_ObjectMapFind(ppu_context* ctx)
{
    const uint32_t m = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    const uint32_t size = M::r32(m + 0x38), pairs = M::r32(m);
    ctx->gpr[3] = 0;
    if (!size) return;
    uint32_t heads = M::r32(m + 0x34);
    if (!heads) heads = m + 0x30;
    for (uint32_t i = M::r32(heads + ((M::r32(key + 0x118) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = pairs + (i << 4);
        if (M::r32(e) == key) {
            const uint64_t at = (uint64_t)pairs + ((uint64_t)i << 4);
            ctx->gpr[3] = (uint32_t)at ? (uint32_t)(at + 4) : 0;
            return;
        }
        i = M::r32(e + 8);
    }
}
template void d3_ObjectMapFind<MemDirect>(ppu_context*);
template void d3_ObjectMapFind<MemOverlay>(ppu_context*);
