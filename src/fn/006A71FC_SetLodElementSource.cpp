// D3FN 006A71FC SetLodElementSource ret=none state=wip
// (component, lod index, section, -, element, alternate): the LOD (0xA4 -> 0x3C [index]) chosen; the target (the
// element's 0xB0, or the element itself) gets the source 0x80..0x88 and the element's 0xD8 a 3-bit mode (0x07000000):
// without the alternate, the section's (64 bytes from the LOD's 0xE4) words 0x1C / 0x20 with the LOD + 136, mode 0;
// with it, mode 2 with the LOD + 192, 0 and half of 0xDC when the LOD's 0xD0 has its top bit, else mode 0 then bits
// 0x28000000 set, with the LOD + 136, 0 and a third of 0xAC.
#include "cpu/decomp.h"

template <class M> void d3_SetLodElementSource(ppu_context* ctx)
{
    const uint32_t e = (uint32_t)ctx->gpr[7];
    const uint32_t lod = M::r32(M::r32(M::r32((uint32_t)ctx->gpr[3] + 0xA4) + 0x3C) + (uint32_t)ctx->gpr[4] * 4u);
    const uint32_t b0 = M::r32(e + 0xB0), t = b0 ? b0 : e;
    if (!(uint32_t)ctx->gpr[8]) {
        const uint32_t sec = M::r32(lod + 0xE4) + ((uint32_t)ctx->gpr[5] << 6);
        M::w32(e + 0xD8, M::r32(e + 0xD8) & ~0x07000000u);
        M::w32(t + 0x80, lod + 136);
        M::w32(t + 0x84, M::r32(sec + 0x1C));
        M::w32(t + 0x88, M::r32(sec + 0x20));
        return;
    }
    if (M::r32(lod + 0xD0) >> 31) {
        M::w32(e + 0xD8, (M::r32(e + 0xD8) & ~0x07000000u) | 0x02000000u);
        M::w32(t + 0x84, 0);
        M::w32(t + 0x80, lod + 192);
        M::w32(t + 0x88, (uint32_t)((int32_t)M::r32(lod + 0xDC) / 2));
        return;
    }
    M::w32(e + 0xD8, M::r32(e + 0xD8) & ~0x07000000u);
    M::w32(t + 0x84, 0);
    const uint32_t third = (uint32_t)((int32_t)M::r32(lod + 0xAC) / 3);
    M::w32(t + 0x80, lod + 136);
    M::w32(t + 0x88, third);
    M::w32(e + 0xD8, M::r32(e + 0xD8) | 0x28000000u);
}
template void d3_SetLodElementSource<MemDirect>(ppu_context*);
template void d3_SetLodElementSource<MemOverlay>(ppu_context*);
