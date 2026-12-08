// D3FN 005ED23C NameMapFindInt ret=r3 state=wip
// TMap<FName, int>::Find's value (map, name as one 64-bit register) (14 callers): the hash is the name's index (the
// high word); 20-byte elements at 0x48 (key 0, value 8, next 0xC), heads 0x7C or inline 0x78, size 0x80. The value
// sign-extended, or -1.
#include "cpu/decomp.h"

template <class M> void d3_NameMapFindInt(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t key = ctx->gpr[4];
    const uint32_t size = M::r32(s + 0x80), elems = M::r32(s + 0x48);
    ctx->gpr[3] = ~0ull;
    if (!size) return;
    uint32_t heads = M::r32(s + 0x7C);
    if (!heads) heads = s + 0x78;
    uint32_t i = M::r32(heads + (((uint32_t)(key >> 32) & (size - 1)) << 2));
    while (i != 0xFFFFFFFFu && M::r64(elems + i * 20u) != key) i = M::r32(elems + i * 20u + 0xC);
    if (i == 0xFFFFFFFFu) return;
    const uint32_t e = elems + i * 20u;
    if (!e || e + 8 == 0) return;
    ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)M::r32(e + 8);
}
template void d3_NameMapFindInt<MemDirect>(ppu_context*);
template void d3_NameMapFindInt<MemOverlay>(ppu_context*);
