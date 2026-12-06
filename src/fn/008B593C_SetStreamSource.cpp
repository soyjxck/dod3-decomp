// D3FN 008B593C SetStreamSource ret=none unused=r3 depth=2
// Set a vertex stream: (stream, buffer, stride, offset, per instance, divider, number of instances). Takes a reference
// on the new buffer and drops the old one's; a last one dropped is left to the lifted body.
#include "d3/draw.h"

D3_LIFTED_DECL(008B593C);

template <class M> void d3_SetStreamSource(ppu_context* ctx)
{
    const uint32_t s = draw::kStreams + (uint32_t)ctx->gpr[3] * 20;
    const uint32_t now = (uint32_t)ctx->gpr[4], old = M::r32(s);
    if (old != now) {
        if (old) {
            const uint32_t refs = M::r32(old + 4);
            if (refs == 1) return D3_LIFTED(M, ctx, 008B593C);
            M::w32(s, now);
            if (now) M::w32(now + 4, M::r32(now + 4) + 1);
            M::w32(old + 4, refs - 1);
        } else {
            M::w32(s, now);
            M::w32(now + 4, M::r32(now + 4) + 1);
        }
    } else if (old && !M::r32(old + 4)) return D3_LIFTED(M, ctx, 008B593C);
    M::w32(s + 4, (uint32_t)ctx->gpr[5]);
    M::w32(s + 8, (uint32_t)ctx->gpr[6]);
    M::w32(s + 0xC, (uint32_t)ctx->gpr[7]);
    M::w32(s + 0x10, (uint32_t)ctx->gpr[8]);
    M::w32(0x0199E75C, (uint32_t)ctx->gpr[9]);
    M::w64(draw::kDirty, M::r64(draw::kDirty) | 3);
}
template void d3_SetStreamSource<MemDirect>(ppu_context*);
template void d3_SetStreamSource<MemOverlay>(ppu_context*);
