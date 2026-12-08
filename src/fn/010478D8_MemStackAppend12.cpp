// D3FN 010478D8 MemStackAppend12 ret=r3 depth=2 state=wip
// TArray<12-byte element, FMemStackAllocator>::operator+= (dst, src) (UAnimNodeBlendBase slot 0x170): unless the
// same array or src is empty, dst grows to count + src's count on the game thread's memory stack (d3/mem_stack.h;
// the old elements copied over, as memcpy does) when that is above its max, then src's elements are appended
// ({ word, word, float }: the float through the FPU, so a signalling NaN comes out quiet). Returns dst.
#include "d3/mem_stack.h"

template <class M> void d3_MemStackAppend12(ppu_context* ctx)
{
    const uint32_t d = (uint32_t)ctx->gpr[3], s = (uint32_t)ctx->gpr[4];
    if (d == s || (int32_t)M::r32(s + 4) <= 0) return;
    const uint32_t cnt = M::r32(d + 4), n = cnt + M::r32(s + 4);
    if ((int32_t)n > (int32_t)M::r32(d + 8)) {
        M::w32(d + 8, n);
        const uint32_t old = M::r32(d);
        if (n) {
            const uint32_t p = memstack::push<M>(ctx, n * 12u, 0xA0);
            M::w32(d, p);
            if (old && cnt) M::move(p, old, ((int32_t)n > (int32_t)cnt ? cnt : n) * 12u);
        }
    }
    const uint32_t k = M::r32(s + 4);
    for (uint32_t i = 0; (int32_t)i < (int32_t)k; i++) {
        const uint32_t to = M::r32(d) + M::r32(d + 4) * 12u + i * 12u, from = M::r32(s) + i * 12u;
        if (!to) continue;
        M::w32(to, M::r32(from));
        M::w32(to + 4, M::r32(from + 4));
        uint32_t f = M::r32(from + 8);
        if ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) f |= 0x00400000u;
        M::w32(to + 8, f);
    }
    M::w32(d + 4, M::r32(d + 4) + k);
    ctx->gpr[3] = d;
}
template void d3_MemStackAppend12<MemDirect>(ppu_context*);
template void d3_MemStackAppend12<MemOverlay>(ppu_context*);
