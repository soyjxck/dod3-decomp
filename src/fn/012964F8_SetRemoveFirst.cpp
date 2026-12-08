// D3FN 012964F8 SetRemoveFirst ret=r3 state=wip
// (set, key) (1 caller; the rendering thread, up to 0.003 ms a frame in the level runs): the first element (24 bytes
// { key, ..., hash next 0x10, hash index 0x14 } in the sparse array at 0) whose key is `key` is unlinked from its hash
// chain (heads at 0x34, inline at 0x30, size 0x38) and freed: it becomes the head of the free list (first free 0x28,
// count 0x2C) and its allocation bit (bits at 0x1C, inline at 0xC) is cleared. Returns 1, or 0 when there is none.
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"

template <class M> void d3_SetRemoveFirst(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    ctx->gpr[3] = 0;
    const uint32_t size = M::r32(s + 0x38);
    if (!size) return;
    const uint32_t h = phash::round1(key);
    uint32_t heads = M::r32(s + 0x34);
    if (!heads) heads = s + 0x30;
    const uint32_t data = M::r32(s);
    uint32_t slot = heads + ((h & (size - 1)) << 2);
    for (;;) {
        const uint32_t idx = M::r32(slot);
        if (idx == 0xFFFFFFFFu) return;
        const uint32_t e = data + idx * 24u;
        if (M::r32(e) != key) {
            slot = e + 0x10;
            continue;
        }
        for (uint32_t p = heads + ((M::r32(e + 0x14) & (size - 1)) << 2);;) {
            const uint32_t j = M::r32(p);
            if (j == 0xFFFFFFFFu) break;
            if (j == idx) {
                M::w32(p, M::r32(e + 0x10));
                break;
            }
            p = data + j * 24u + 0x10;
        }
        const uint32_t first = (int32_t)M::r32(s + 0x2C) > 0 ? M::r32(s + 0x28) : 0xFFFFFFFFu;
        M::w32(M::r32(s) + idx * 24u, first);
        const uint32_t bits = M::r32(s + 0x1C);
        M::w32(s + 0x28, idx);
        M::w32(s + 0x2C, M::r32(s + 0x2C) + 1);
        const uint32_t word = (bits ? bits : s + 0xC) + ((uint32_t)((int32_t)idx / 32) << 2);
        M::w32(word, M::r32(word) & ~(1u << (idx & 31)));
        ctx->gpr[3] = 1;
        return;
    }
}
template void d3_SetRemoveFirst<MemDirect>(ppu_context*);
template void d3_SetRemoveFirst<MemOverlay>(ppu_context*);
