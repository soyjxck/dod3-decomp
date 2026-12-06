// D3FN 00E9FE6C strncpy ret=r3 depth=1
// strncpy(destination, source, size): copies up to the zero, and fills the rest of the size with zeros.
#include "cpu/decomp.h"

template <class M> void d3_strncpy(ppu_context* ctx)
{
    const uint32_t dst = (uint32_t)ctx->gpr[3], src = (uint32_t)ctx->gpr[4], n = (uint32_t)ctx->gpr[5];
    uint32_t i = 0;
    while (i < n) {
        // The 16-byte block this byte is in: the guest's loads stay in it too, as far as its zero
        const uint32_t from = (src + i) & 15u;
        uint32_t m = 16 - from, zero;
        if (m > n - i) m = n - i;
        uint8_t b[16];
        M::rd((src + i) & ~15u, b, 16);
        for (zero = 0; zero < m && b[from + zero]; zero++) {}
        M::wr(dst + i, b + from, zero);
        i += zero;
        if (zero < m) {
            M::fill(dst + i, 0, n - i);
            break;
        }
    }
    ctx->gpr[3] = dst;
}
template void d3_strncpy<MemDirect>(ppu_context*);
template void d3_strncpy<MemOverlay>(ppu_context*);
