// D3FN 002D05DC QwordMapFind ret=r3 state=wip
// (object, 64-bit key) (2 callers): the value (8) of the pair whose key (0) is `key` in the object's map (20-byte pairs
// at 0xF8, next at 0xC; hash heads at 0x12C or inline at 0x128, size 0x130; the hash is the key's high word); 0 when
// it is missing.
#include "cpu/decomp.h"

template <class M> void d3_QwordMapFind(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t key = ctx->gpr[4];
    const uint32_t size = M::r32(s + 0x130), pairs = M::r32(s + 0xF8);
    ctx->gpr[3] = 0;
    if (!size) return;
    uint32_t heads = M::r32(s + 0x12C);
    if (!heads) heads = s + 0x128;
    for (uint32_t i = M::r32(heads + (((uint32_t)(key >> 32) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = pairs + i * 20u;
        if (M::r64(e) == key) {
            ctx->gpr[3] = e ? M::r32(e + 8) : 0;
            return;
        }
        i = M::r32(e + 0xC);
    }
}
template void d3_QwordMapFind<MemDirect>(ppu_context*);
template void d3_QwordMapFind<MemOverlay>(ppu_context*);
