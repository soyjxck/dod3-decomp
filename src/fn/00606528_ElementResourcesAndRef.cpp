// D3FN 00606528 ElementResourcesAndRef ret=none unused=r3 depth=2
// (proxy, ref, out) (6 callers): out[i] = each element's word at 0x18 (the mesh at 4: 12-byte entries, count 0xD4),
// the rest of out's 16 words zero; then *ref = the mesh's ref-counted object at 0x19C (AddRef: its count at 4 up by
// one), and the object it held released: count down by one, and at 0 its virtual 4 (the destructor) called.
#include "cpu/decomp.h"

template <class M> void d3_ElementResourcesAndRef(ppu_context* ctx)
{
    const uint32_t o = M::r32((uint32_t)ctx->gpr[3] + 4), ref = (uint32_t)ctx->gpr[4], out = (uint32_t)ctx->gpr[5];
    const uint32_t old = M::r32(ref);
    uint32_t i = 0;
    for (; i < M::r32(o + 0xD4); i++) M::w32(out + 4 * i, M::r32(o + 12 * i + 0x18));
    for (uint32_t k = i; k < 16; k++) M::w32(out + 4 * k, 0);
    const uint32_t n = M::r32(o + 0x19C);
    M::w32(ref, n);
    if (n) M::w32(n + 4, M::r32(n + 4) + 1);
    if (!old) return;
    const uint32_t c = M::r32(old + 4) - 1;
    M::w32(old + 4, c);
    if (c) return;
    const uint32_t code = M::r32(M::r32(M::r32(old) + 4));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[3] = old;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_ElementResourcesAndRef<MemDirect>(ppu_context*);
template void d3_ElementResourcesAndRef<MemOverlay>(ppu_context*);
