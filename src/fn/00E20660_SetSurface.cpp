// D3FN 00E20660 SetSurface ret=none unused=r3
// cellGcmSetSurface's 32 words (context, surface, window x origin, window y origin): the colour and depth DMA contexts
// (0xFEED0000 plus each location byte), the surface format word, pitches and offsets, the depth pitch and offset, the
// antialias control, the window offset, the clip, and the shader window (height less its 4096 bit, and the two
// origins). Not enough room before the buffer's end: the lifted body, callback and all.
#include "d3/gcm.h"
D3_LIFTED_DECL(00E20660);

namespace {
inline uint32_t log2_floor(uint32_t v) { return 31u - (uint32_t)(v ? __builtin_clz(v) : 32); }
}  // namespace

template <class M> void d3_SetSurface(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], s = (uint32_t)ctx->gpr[4];
    const uint32_t a5 = (uint32_t)ctx->gpr[5], a6 = (uint32_t)ctx->gpr[6];
    const uint32_t cur = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, cur, 128)) return D3_LIFTED(M, ctx, 00E20660);
    const uint32_t w = M::r16(s + 0x34), h = M::r16(s + 0x36);
    const uint32_t x = M::r16(s + 0x38), y = M::r16(s + 0x3A);
    M::w32(cur + 0x00, 0x00040194);
    M::w32(cur + 0x04, M::r8(s + 4) + 0xFEED0000u);
    M::w32(cur + 0x08, 0x0004018C);
    M::w32(cur + 0x0C, M::r8(s + 5) + 0xFEED0000u);
    M::w32(cur + 0x10, 0x000801B4);
    M::w32(cur + 0x14, M::r8(s + 6) + 0xFEED0000u);
    M::w32(cur + 0x18, M::r8(s + 7) + 0xFEED0000u);
    M::w32(cur + 0x1C, 0x00040198);
    M::w32(cur + 0x20, M::r8(s + 0x29) + 0xFEED0000u);
    M::w32(cur + 0x24, 0x00180208);
    M::w32(cur + 0x28, M::r8(s + 2) | (M::r8(s + 0x28) << 5) | (M::r8(s) << 8) | (M::r8(s + 1) << 12) |
                           (log2_floor(w) << 16) | (log2_floor(h) << 24));
    M::w32(cur + 0x2C, M::r32(s + 0x18));
    M::w32(cur + 0x30, M::r32(s + 0x08));
    M::w32(cur + 0x34, M::r32(s + 0x2C));
    M::w32(cur + 0x38, M::r32(s + 0x0C));
    M::w32(cur + 0x3C, M::r32(s + 0x1C));
    M::w32(cur + 0x40, 0x0004022C);
    M::w32(cur + 0x44, M::r32(s + 0x30));
    M::w32(cur + 0x48, 0x00100280);
    M::w32(cur + 0x4C, M::r32(s + 0x20));
    M::w32(cur + 0x50, M::r32(s + 0x24));
    M::w32(cur + 0x54, M::r32(s + 0x10));
    M::w32(cur + 0x58, M::r32(s + 0x14));
    M::w32(cur + 0x5C, 0x00040220);
    M::w32(cur + 0x60, M::r8(s + 3));
    M::w32(cur + 0x64, 0x000402B8);
    M::w32(cur + 0x68, x | y << 16);
    M::w32(cur + 0x6C, 0x00080200);
    M::w32(cur + 0x70, x | w << 16);
    M::w32(cur + 0x74, y | h << 16);
    M::w32(cur + 0x78, 0x00041D88);
    M::w32(cur + 0x7C, (h - (h >> 12 & 1)) | a5 << 12 | a6 << 16);
    M::w32(c + gcm::kCurrent, cur + 128);
}
template void d3_SetSurface<MemDirect>(ppu_context*);
template void d3_SetSurface<MemOverlay>(ppu_context*);
