// D3FN 013726F0 ReflectionDataDelete ret=none depth=2 state=wip
// The deleting destructor (slot 0x4 of vtable 016D2FB8) (object or 0): vtable 016D2FB8 and a run of words cleared;
// the 288-byte entries of the array at 0x50C (count 0x510, read once) free their arrays at 0x100 and 0x60; then nine
// arrays are emptied and freed through 00010230 (data, count, capacity words as the original orders them), the base
// vtable 01639EA4 is set and the object freed.
// D3ALSO 00010230
#include "cpu/decomp.h"

template <class M> void d3_ReflectionDataDelete(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    if (!s) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    const auto free_array = [&](uint32_t data, uint32_t a, uint32_t b) {
        const uint32_t p = M::r32(data);
        M::w32(a, 0);
        M::w32(b, 0);
        if (!p) return;
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 00010230);
        M::w32(data, 0);
    };
    M::w32(s + 0x538, 0);
    M::w32(s, 0x016D2FB8u);
    M::w32(s + 0x534, 0);
    M::w32(s + 0x52C, 0);
    M::w32(s + 0x528, 0);
    const int32_t n = (int32_t)M::r32(s + 0x510);
    M::w32(s + 0x520, 0);
    M::w32(s + 0x51C, 0);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(s + 0x50C) + (uint32_t)i * 288u;
        free_array(e + 0x100, e + 0x114, e + 0x110);
        free_array(e + 0x60, e + 0x74, e + 0x70);
    }
    static const uint16_t kArrays[9][3] = { { 0x50C, 0x514, 0x510 }, { 0x500, 0x508, 0x504 }, { 0x4D0, 0x4D8, 0x4D4 },
                                            { 0x480, 0x494, 0x490 }, { 0x3E0, 0x3F4, 0x3F0 }, { 0x360, 0x374, 0x370 },
                                            { 0x2C0, 0x2D4, 0x2D0 }, { 0x240, 0x254, 0x250 }, { 0x1A0, 0x1B4, 0x1B0 } };
    for (const auto& a : kArrays) free_array(s + a[0], s + a[1], s + a[2]);
    M::w32(s, 0x01639EA4u);
    ctx->gpr[3] = s;
    D3_CALL(M, ctx, 00010230);
    ctx->gpr[1] = sp;
}
template void d3_ReflectionDataDelete<MemDirect>(ppu_context*);
template void d3_ReflectionDataDelete<MemOverlay>(ppu_context*);
