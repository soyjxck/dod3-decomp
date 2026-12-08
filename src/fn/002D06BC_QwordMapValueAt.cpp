// D3FN 002D06BC QwordMapValueAt ret=r3 state=wip
// (object, 64-bit key) (6 callers): the address of the value (8) of the pair whose key (0) is `key` in the object's map
// (48-byte pairs at 0x170, next at 0x28; hash heads at 0x1A4 or inline at 0x1A0, size 0x1A8; the hash is the key's
// high word); 0 when it is missing.
#include "cpu/decomp.h"

template <class M> void d3_QwordMapValueAt(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t key = ctx->gpr[4];
    const uint32_t size = M::r32(s + 0x1A8), pairs = M::r32(s + 0x170);
    ctx->gpr[3] = 0;
    if (!size) return;
    uint32_t heads = M::r32(s + 0x1A4);
    if (!heads) heads = s + 0x1A0;
    for (uint32_t i = M::r32(heads + (((uint32_t)(key >> 32) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = pairs + i * 48u;
        if (M::r64(e) == key) {
            const uint64_t at = (uint64_t)pairs + (uint64_t)i * 48u;
            ctx->gpr[3] = (uint32_t)at ? (uint32_t)(at + 8) : 0;
            return;
        }
        i = M::r32(e + 0x28);
    }
}
template void d3_QwordMapValueAt<MemDirect>(ppu_context*);
template void d3_QwordMapValueAt<MemOverlay>(ppu_context*);
