// D3FN 00F47F78 KeyedSetFindId ret=none state=wip
// TSet::FindId (out id, set, key) (4 callers) for 100-byte elements keyed by a structure: the hash is UE3's pointer
// hash of the key's words at 8 then 4 (d3/pointer_hash.h); a candidate (heads 0x34 or inline 0x30, size 0x38, next at 0x5C)
// matches on its 0x1C, 0x20, 0x38, 0x3C and 0x30 against the key's 4, 8, 0x20, 0x24 and 0x18, and on flag bits (0x28's
// 0x80000000 and 0x40000000 against the key's 0x10; 0x34's 0x80000000 and 0x20000000 against its 0x1C). *out = the
// element's index, or -1.
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"

template <class M> void d3_KeyedSetFindId(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], set = (uint32_t)ctx->gpr[4], k = (uint32_t)ctx->gpr[5];
    const uint32_t size = M::r32(set + 0x38);
    if (!size) {
        M::w32(out, 0xFFFFFFFFu);
        return;
    }
    const uint32_t a = M::r32(k + 8), b = M::r32(k + 4);
    const uint32_t h = phash::pair(a, b);
    uint32_t heads = M::r32(set + 0x34);
    if (!heads) heads = set + 0x30;
    const uint32_t elems = M::r32(set);
    for (uint32_t i = M::r32(heads + ((h & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = elems + i * 100u;
        const uint32_t f28 = M::r32(e + 0x28), k10 = M::r32(k + 0x10), f34 = M::r32(e + 0x34), k1c = M::r32(k + 0x1C);
        if (M::r32(e + 0x1C) == b && M::r32(e + 0x20) == a && !((f28 ^ k10) & 0xC0000000u) &&
            M::r32(e + 0x38) == M::r32(k + 0x20) && M::r32(e + 0x3C) == M::r32(k + 0x24) &&
            M::r32(e + 0x30) == M::r32(k + 0x18) && !((f34 ^ k1c) & 0xA0000000u)) {
            M::w32(out, i);
            return;
        }
        i = M::r32(e + 0x5C);
    }
    M::w32(out, 0xFFFFFFFFu);
}
template void d3_KeyedSetFindId<MemDirect>(ppu_context*);
template void d3_KeyedSetFindId<MemOverlay>(ppu_context*);
