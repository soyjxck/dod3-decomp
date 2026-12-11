// D3FN 00A6DCF0 ItemBestValue ret=r3,f1
// USqex03ItemManager slot 0x174 (manager, kind): the largest value (4 of the 8-byte entries at 0x78, count 0x7C) over
// the items whose record (0x40 -> 0x74, 36 bytes, -> 0xC -> 0x44 -> 0x8C, 84 bytes) has, for the kind (0..3), a
// field above the constant at 0008B6F0 (0x18/0x1C, 0x20/0x24, 0x28/0x2C, 0x30/0x34/0x38; the last one taken on a
// NaN too); the constant when none. Compares as the original's (NaNs included). r3 is left with the entry pointer
// past the last entry (0x78 + 8 * count; 0x78 itself when the count is not above 0, whatever the kind), as the
// original leaves it (a virtual slot: its callers are not all known).
#include "cpu/decomp.h"

template <class M> void d3_ItemBestValue(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const int32_t kind = (int32_t)ctx->gpr[4];
    const double c = (double)d3_rf<M>(0x0008B6F0);
    double best = c;
    const int32_t n = (int32_t)M::r32(s + 0x7C);
    const uint32_t a = M::r32(s + 0x78);
    if (kind >= 0 && kind <= 3) {
        const uint32_t t1 = M::r32(M::r32(s + 0x40) + 0x74), t2 = M::r32(M::r32(s + 0x44) + 0x8C);
        for (int32_t i = 0; i < n; i++) {
            const uint32_t e = a + (uint32_t)i * 8u;
            const uint32_t r = t2 + M::r32(t1 + M::r32(e) * 36u + 0xC) * 84u;
            const auto f = [&](uint32_t off) { return (double)d3_rf<M>(r + off); };
            bool take;
            if (kind == 3) {
                const double z = f(0x38);
                take = f(0x30) > c || f(0x34) > c || !(z < c || z == c);
            } else {
                const uint32_t o = 0x18 + (uint32_t)kind * 8u;
                take = f(o) > c || f(o + 4) > c;
            }
            if (!take) continue;
            const double v = (double)d3_rf<M>(e + 4);
            if (!(best > v || best == v)) best = v;
        }
    }
    ctx->fpr[1] = best;
    ctx->gpr[3] = n > 0 ? a + (uint32_t)n * 8u : a;
}
template void d3_ItemBestValue<MemDirect>(ppu_context*);
template void d3_ItemBestValue<MemOverlay>(ppu_context*);
