// D3FN 003220C0 PropagateChildScale ret=r3 depth=2
// (owner, node, parent data) (2 callers, itself one of them): for each child key of the node (64-bit keys at 0x5C,
// count 0x60 read each time), the child object from the owner's first map (20-byte pairs at 0xF8 { key, value 8,
// next 0xC }, heads 0x12C or inline 0x128, size 0x130) and its data from the second (48-byte elements at 0x1AC { key,
// data 8, next 0x28 }, heads 0x1E0 or inline 0x1DC, size 0x1E4); both hash a key by its high word. When both are
// there: the child's top bit of 0x68 set, its data's two floats scaled by the parent's (PPC NaN steps), flags 0x20000000
// and 0x10000000 of the parent's 0x1C added to its 0x1C, and the same done for the child's own children.
// r3 is left as the original leaves it: the node's count (0x60) as read by the loop's last test.
// D3ALSO 003220C0
#include "d3/ppc_fp.h"

namespace {
// The element holding `key` in a chained map, or 0 (as a 64-bit sum, as the original keeps it).
template <class M> uint64_t find64(uint32_t elems, uint32_t heads, uint32_t inline_heads, uint32_t size, uint32_t stride,
                                   uint32_t next, uint64_t key)
{
    if (!size) return 0;
    if (!heads) heads = inline_heads;
    for (uint32_t i = M::r32(heads + (((uint32_t)(key >> 32) & (size - 1)) << 2)); i != 0xFFFFFFFFu;) {
        const uint32_t e = elems + i * stride;
        if (M::r64(e) == key) return (uint64_t)elems + (uint64_t)i * stride;
        i = M::r32(e + next);
    }
    return 0;
}
}  // namespace

template <class M> void d3_PropagateChildScale(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], node = (uint32_t)ctx->gpr[4], parent = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    uint32_t n = 0;
    for (uint32_t i = 0, off = 0; (int32_t)i < (int32_t)(n = M::r32(node + 0x60)); i++, off += 8) {
        const uint64_t key = M::r64(M::r32(node + 0x5C) + off);
        const uint64_t a = find64<M>(M::r32(s + 0xF8), M::r32(s + 0x12C), s + 0x128, M::r32(s + 0x130), 20, 0xC, key);
        const uint32_t child = (uint32_t)a ? M::r32((uint32_t)a + 8) : 0;
        const uint64_t b = find64<M>(M::r32(s + 0x1AC), M::r32(s + 0x1E0), s + 0x1DC, M::r32(s + 0x1E4), 48, 0x28, key);
        const uint32_t d = (uint32_t)b ? (uint32_t)(b + 8) : 0;
        if (!child || !d) continue;
        M::w32(child + 0x68, M::r32(child + 0x68) | 0x80000000u);
        d3_wf<M>(d, fp::Ppc::mul(d3_rf<M>(d), d3_rf<M>(parent)));
        uint32_t f = M::r32(d + 0x1C);
        d3_wf<M>(d + 4, fp::Ppc::mul(d3_rf<M>(d + 4), d3_rf<M>(parent + 4)));
        f |= M::r32(parent + 0x1C) & 0x20000000u;
        M::w32(d + 0x1C, f);
        f |= M::r32(parent + 0x1C) & 0x10000000u;
        M::w32(d + 0x1C, f);
        ctx->gpr[1] = entry - 0xB0;
        ctx->gpr[3] = s;
        ctx->gpr[4] = child;
        ctx->gpr[5] = d;
        D3_CALL(M, ctx, 003220C0);
        ctx->gpr[1] = entry;
    }
    ctx->gpr[3] = n;
}
template void d3_PropagateChildScale<MemDirect>(ppu_context*);
template void d3_PropagateChildScale<MemOverlay>(ppu_context*);
