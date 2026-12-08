// D3FN 0104B868 SetRemoveKey ret=r3 state=wip
// TSet::Remove (set, key) (3 callers): every element (16 bytes { key, -, hash next, hash index } in the sparse array at
// 0) whose key is `key` is unlinked from its hash chain (heads at 0x34, inline at 0x30, size 0x38) and freed: it
// becomes the head of the free list (first free 0x28, count 0x2C) and its allocation bit (bits at 0x1C, inline at 0xC)
// is cleared. Returns how many were removed. The chain is walked from the key's bucket as the original walks it,
// re-reading the slot after each removal.
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"

template <class M> void d3_SetRemoveKey(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], key = (uint32_t)ctx->gpr[4];
    int32_t removed = 0;
    uint32_t size = M::r32(s + 0x38);
    if (!size) {
        ctx->gpr[3] = 0;
        return;
    }
    uint32_t heads = M::r32(s + 0x34);
    uint32_t slot = (heads ? heads : s + 0x30) + ((phash::round1(key) & (size - 1)) << 2);
    for (;;) {
        const uint32_t idx = M::r32(slot);
        if (idx == 0xFFFFFFFFu) break;
        const uint32_t data = M::r32(s), e = data + (idx << 4);
        if (M::r32(e) != key) {
            slot = e + 8;
            continue;
        }
        if (size)
            for (uint32_t p = (heads ? heads : s + 0x30) + ((M::r32(e + 0xC) & (size - 1)) << 2);;) {
                const uint32_t j = M::r32(p);
                if (j == 0xFFFFFFFFu) break;
                if (j == idx) {
                    M::w32(p, M::r32(e + 8));
                    break;
                }
                p = data + (j << 4) + 8;
            }
        const uint32_t first = (int32_t)M::r32(s + 0x2C) > 0 ? M::r32(s + 0x28) : 0xFFFFFFFFu;
        M::w32(M::r32(s) + (idx << 4), first);
        const uint32_t bits = M::r32(s + 0x1C);
        M::w32(s + 0x28, idx);
        M::w32(s + 0x2C, M::r32(s + 0x2C) + 1);
        const uint32_t word = (bits ? bits : s + 0xC) + ((uint32_t)((int32_t)idx / 32) << 2);
        M::w32(word, M::r32(word) & ~(1u << (idx & 31)));
        removed++;
        size = M::r32(s + 0x38);
        heads = M::r32(s + 0x34);
    }
    ctx->gpr[3] = (uint64_t)(int64_t)removed;
}
template void d3_SetRemoveKey<MemDirect>(ppu_context*);
template void d3_SetRemoveKey<MemOverlay>(ppu_context*);
