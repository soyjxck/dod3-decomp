// D3FN 00F32F20 SetConditionalRehash ret=r3 depth=2 state=wip
// TSet::ConditionalRehash (set, hashed elements, allow shrinking) (62 callers): the bucket count wanted is 1 below 4
// elements, else the power of two at or above elements / 2 + 8. With elements above 0 and no hash yet, too small a
// hash, or (when shrinking is allowed) too large a one: the hash is freed (appRealloc to 0), the new size stored,
// allocated (inline at 0x30 for one bucket; appRealloc for more), every bucket set to -1, and every allocated element
// (16 bytes { key, -, hash next 8, hash index 0xC } in the sparse array at 0; allocation bits at 0x1C or inline at 0xC,
// count 0x20) hashed in again in index order (TConstSetBitIterator, as the original reads it). Returns 1 when it
// rehashed, else 0.
// D3ALSO 0001028C
#include "cpu/decomp.h"
#include "d3/pointer_hash.h"

template <class M> void d3_SetConditionalRehash(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], n = (uint32_t)ctx->gpr[4];
    const bool shrink = (uint32_t)ctx->gpr[5] != 0;
    uint32_t want = 1;
    if (n >= 4) {
        const uint32_t arg = (n >> 1) + 8;
        const uint32_t clz1 = arg - 1 ? (uint32_t)__builtin_clz(arg - 1) : 32;
        const uint32_t clz0 = arg ? (uint32_t)__builtin_clz(arg) : 32;
        want = 1u << ((32 - clz1) & (clz0 == 32 ? 0u : ~0u));
    }
    ctx->gpr[3] = 0;
    if ((int32_t)n <= 0) return;
    const int32_t hs = (int32_t)M::r32(s + 0x38);
    if (hs && !(hs < (int32_t)want) && (hs <= (int32_t)want || !shrink)) return;
    const uint64_t entry = ctx->gpr[1];
    const auto realloc_ = [&](uint32_t p, uint32_t bytes) {
        ctx->gpr[1] = entry - 0xB0;
        ctx->gpr[3] = p;
        ctx->gpr[4] = bytes;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    uint32_t h = M::r32(s + 0x34);
    M::w32(s + 0x38, want);
    uint32_t size = want;
    if (h) {
        h = realloc_(h, 0);
        size = M::r32(s + 0x38);
        M::w32(s + 0x34, h);
    }
    if (size) {
        if (size <= 1) {
            if (h) M::w32(s + 0x34, realloc_(h, 0));
        } else
            M::w32(s + 0x34, realloc_(h, size * 4));
        for (int32_t i = 0; i < (int32_t)M::r32(s + 0x38); i++) {
            uint32_t heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(heads + (((uint32_t)i & (M::r32(s + 0x38) - 1)) << 2), 0xFFFFFFFFu);
        }
        // TConstSetBitIterator over the allocation bits.
        uint32_t word = 0, base = 0, unvisited = ~0u, mask = 0;
        int32_t cur;
        const auto find = [&]() {
            uint32_t bits = M::r32(s + 0x1C);
            if (!bits) bits = s + 0xC;
            uint32_t rem = M::r32(bits + word * 4) & unvisited;
            while (!rem) {
                word++;
                base += 32;
                const int32_t num = (int32_t)M::r32(s + 0x20);
                if ((int32_t)word > (num - 1) / 32) {
                    cur = num;
                    return;
                }
                rem = M::r32(bits + word * 4);
                unvisited = ~0u;
            }
            mask = (rem & (rem - 1)) ^ rem;
            cur = (int32_t)(base + 31 - (uint32_t)__builtin_clz(mask));
        };
        find();
        while (cur < (int32_t)M::r32(s + 0x20)) {
            const uint32_t e = M::r32(s) + ((uint32_t)cur << 4);
            const uint32_t hi = phash::round1(M::r32(e)) & (M::r32(s + 0x38) - 1);
            M::w32(e + 0xC, hi);
            uint32_t heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(e + 8, M::r32(heads + ((hi & (M::r32(s + 0x38) - 1)) << 2)));
            heads = M::r32(s + 0x34);
            if (!heads) heads = s + 0x30;
            M::w32(heads + ((hi & (M::r32(s + 0x38) - 1)) << 2), (uint32_t)cur);
            unvisited &= ~mask;
            find();
        }
    }
    ctx->gpr[3] = 1;
}
template void d3_SetConditionalRehash<MemDirect>(ppu_context*);
template void d3_SetConditionalRehash<MemOverlay>(ppu_context*);
