// D3FN 00E21D18 SetFragmentProgram ret=none unused=r3 depth=1
// The words of cellGcmSetFragmentProgram(context, program, location): where it is, which inputs it reads, how each
// texture coordinate is interpolated, and its control word.
#include "d3/gcm.h"

D3_LIFTED_DECL(00E21D18);

template <class M> void d3_SetFragmentProgram(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 16 + 16 * 8 + 8)) return D3_LIFTED(M, ctx, 00E21D18);
    uint32_t used = M::r16(p + 8), flat = M::r16(p + 0xA), centre = M::r16(p + 0xC);
    M::w32(at, 0x000408E4);
    M::w32(at + 4, (M::r32(p) & 0x1FFFFFFF) | ((uint32_t)ctx->gpr[5] + 1));
    M::w32(at + 8, 0x00041FF4);
    M::w32(at + 12, M::r32(p + 4));
    at += 16;
    for (uint32_t m = 0x00040B40; used; used >>= 1, flat >>= 1, centre >>= 1, m += 4)
        if (used & 1) {
            M::w32(at, m);
            M::w32(at + 4, (flat & 1) | (centre & 1) << 4);
            at += 8;
        }
    const uint32_t registers = M::r8(p + 0x14);
    M::w32(at, 0x00041D60);
    M::w32(at + 4, (registers <= 1 ? 0x02000000 : registers << 24) | M::r32(p + 0x10));
    M::w32(c + gcm::kCurrent, at + 8);
}
template void d3_SetFragmentProgram<MemDirect>(ppu_context*);
template void d3_SetFragmentProgram<MemOverlay>(ppu_context*);
