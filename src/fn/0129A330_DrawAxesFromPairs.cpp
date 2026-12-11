// D3FN 0129A330 DrawAxesFromPairs ret=none unused=f1,r3 depth=2
// (object, src) (1 caller): a 3x4 matrix in the frame at 0x70 (rows { 0, 0, 0, 1 }) filled from src's floats: row 0 x,
// y, w, z from src 0..0xC, row 1 from src 0x10..0x1C, row 2 x, y from src 0x20/0x24 (through the FPU: a signalling NaN
// comes out quiet); then, with up to 48 of the object's 0x66 (none: nothing), 008B4D64 (object's 0x2C, 0, its 0x64,
// that count, the matrix, -1). The original calls the empty 00018EF0 (object) first when flag 0x80000000 of 0x10 is
// clear.
// D3ALSO 008B4D64
#include "cpu/decomp.h"

template <class M> void d3_DrawAxesFromPairs(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], src = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t m = (uint32_t)(sp - 0xB0) + 0x70;
    for (uint32_t k = 0; k < 48; k += 4) M::w32(m + k, (k & 0xC) == 0xC ? 0x3F800000u : 0);
    const auto qf = [](uint32_t f) {
        return ((f & 0x7F800000u) == 0x7F800000u && (f & 0x007FFFFFu)) ? f | 0x00400000u : f;
    };
    for (uint32_t r = 0; r < 3; r++) {
        const uint32_t from = src + r * 16u, row = m + r * 16u;
        M::w32(row, qf(M::r32(from)));
        M::w32(row + 4, qf(M::r32(from + 4)));
        if (r < 2) {
            M::w32(row + 0xC, qf(M::r32(from + 8)));
            M::w32(row + 8, qf(M::r32(from + 0xC)));
        }
    }
    uint32_t n = M::r16(s + 0x66);
    if ((int32_t)n >= 48) n = 48;
    else if ((int32_t)n <= 0) return;
    ctx->gpr[1] = sp - 0xB0;
    ctx->gpr[3] = M::r32(s + 0x2C);
    ctx->gpr[4] = 0;
    ctx->gpr[5] = M::r16(s + 0x64);
    ctx->gpr[6] = n;
    ctx->gpr[7] = m;
    ctx->gpr[8] = ~0ull;
    D3_CALL(M, ctx, 008B4D64);
    ctx->gpr[1] = sp;
}
template void d3_DrawAxesFromPairs<MemDirect>(ppu_context*);
template void d3_DrawAxesFromPairs<MemOverlay>(ppu_context*);
