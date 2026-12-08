// D3FN 0135ED48 DestroyBlendSet ret=none depth=2 state=wip
// The destructor at slot 0 of vtable 016D2FB8 (object): its own vtable written back, six words cleared, then each of
// its 288-byte entries (0x50C, count 0x510 read once) empties two arrays (data 0x100 and 0x60), then nine arrays of
// its own; an array is emptied as the original does: its two count words cleared, its data freed (appFree, 00010230)
// when set and the pointer cleared. Last, the base class's vtable (01639EA4).
// D3ALSO 00010230
#include "cpu/decomp.h"
#include <initializer_list>

template <class M> void d3_DestroyBlendSet(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t entry = ctx->gpr[1];
    const auto empty = [&](uint32_t base, uint32_t data, uint32_t a, uint32_t b) {
        const uint32_t p = M::r32(base + data);
        M::w32(base + a, 0);
        M::w32(base + b, 0);
        if (!p) return;
        ctx->gpr[1] = entry - 0xA0;
        ctx->gpr[3] = p;
        D3_CALL(M, ctx, 00010230);
        ctx->gpr[1] = entry;
        M::w32(base + data, 0);
    };
    const int32_t n = (int32_t)M::r32(s + 0x510);
    M::w32(s + 0x538, 0);
    M::w32(s, 0x016D2FB8);
    for (const uint32_t k : { 0x534u, 0x52Cu, 0x528u, 0x520u, 0x51Cu }) M::w32(s + k, 0);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = M::r32(s + 0x50C) + (uint32_t)i * 288u;
        empty(e, 0x100, 0x114, 0x110);
        empty(e, 0x60, 0x74, 0x70);
    }
    empty(s, 0x50C, 0x514, 0x510);
    empty(s, 0x500, 0x508, 0x504);
    empty(s, 0x4D0, 0x4D8, 0x4D4);
    static const uint32_t kArrays[] = { 0x480, 0x3E0, 0x360, 0x2C0, 0x240, 0x1A0 };
    for (const uint32_t a : kArrays) empty(s, a, a + 0x14, a + 0x10);
    M::w32(s, 0x01639EA4);
    ctx->gpr[3] = 0x01639EA4;
}
template void d3_DestroyBlendSet<MemDirect>(ppu_context*);
template void d3_DestroyBlendSet<MemOverlay>(ppu_context*);
