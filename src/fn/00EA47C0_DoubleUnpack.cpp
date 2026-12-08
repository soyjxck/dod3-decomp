// D3FN 00EA47C0 DoubleUnpack ret=r3 state=wip
// (out, f1) (6 callers): a double unpacked into { exponent + 15360 (rebiased; 0 at 0), 64-bit mantissa with its
// leading one at the top (8) }: a denormal or zero is normalised by shifting its highest set bit up, the shift taken
// off the exponent (52 for zero, whose mantissa is the top bit alone). The sign is not kept. Returns out. (The
// original's two stores of f1 below the stack pointer are scratch.)
#include "cpu/decomp.h"
#include <string.h>

template <class M> void d3_DoubleUnpack(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3];
    uint64_t bits;
    memcpy(&bits, &ctx->fpr[1], 8);
    const uint32_t e = (uint32_t)(bits >> 52) & 0x7FF;
    const uint64_t top = 0x8000000000000000ull;
    M::w64(out + 8, top);
    uint32_t shift = 0;
    if (bits & 0x7FF0000000000000ull) M::w64(out + 8, ((bits << 11) & 0x7FFFFFFFFFFFF800ull) | top);
    else {
        const uint64_t m = bits & 0x000FFFFFFFFFFFFFull;
        uint32_t s = 12;
        while (s < 64 && !((top >> s) & m)) s++;
        shift = s - 12;
        M::w64(out + 8, (s < 64 ? m << s : 0) | top);
    }
    M::w32(out, (e & 0xFFFF) + 15360 - shift);
    ctx->gpr[3] = out;
}
template void d3_DoubleUnpack<MemDirect>(ppu_context*);
template void d3_DoubleUnpack<MemOverlay>(ppu_context*);
