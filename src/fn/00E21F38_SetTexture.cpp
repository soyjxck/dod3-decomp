// D3FN 00E21F38 SetTexture ret=none state=wip
// cellGcmSetTexture (context, index, texture, border) (1 caller, the rendering thread): nine words for texture unit
// `index` (as a byte): offset + format (0x1A00 + 32 i, two words; the format word built from the CellGcmTexture's
// location + 1, cubemap, dimension, format and mipmap bytes and border << 3), image rect (0x1A18 + 32 i: width << 16 |
// height), control3 (0x1840 + 4 i: depth << 20 | pitch) and control1 (0x1A10 + 32 i: remap). Not enough room before
// the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E21F38);

template <class M> void d3_SetTexture(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 36)) return D3_LIFTED(M, ctx, 00E21F38);
    const uint32_t i = (uint32_t)ctx->gpr[4] & 0xFF, t = (uint32_t)ctx->gpr[5], border = (uint32_t)ctx->gpr[6] & 0xFF;
    const uint32_t format = border << 3 | (uint32_t)M::r8(t) << 8 | ((uint32_t)M::r8(t + 0xE) + 1) | (uint32_t)M::r8(t + 3) << 2 |
                            (uint32_t)M::r8(t + 2) << 4 | (uint32_t)M::r8(t + 1) << 16;
    const uint32_t rect = (uint32_t)M::r16(t + 8) << 16 | M::r16(t + 0xA);
    const uint32_t control3 = (uint32_t)M::r16(t + 0xC) << 20 | M::r32(t + 0x10);
    const uint32_t offset = M::r32(t + 0x14), remap = M::r32(t + 4);
    M::w32(cur + 8, format);
    M::w32(cur, 0x00080000u | (0x1A00 + 32 * i));
    M::w32(cur + 4, offset);
    M::w32(c + gcm::kCurrent, cur + 36);
    M::w32(cur + 16, rect);
    M::w32(cur + 12, 0x00040000u | (0x1A18 + 32 * i));
    M::w32(cur + 24, control3);
    M::w32(cur + 20, 0x00040000u | (0x1840 + 4 * i));
    M::w32(cur + 32, remap);
    M::w32(cur + 28, 0x00040000u | (0x1A10 + 32 * i));
}
template void d3_SetTexture<MemDirect>(ppu_context*);
template void d3_SetTexture<MemOverlay>(ppu_context*);
