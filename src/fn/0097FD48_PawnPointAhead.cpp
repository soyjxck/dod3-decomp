// D3FN 0097FD48 PawnPointAhead ret=r3,f1 depth=2
// ASqex03GamePawn slot 0xAA0 (pawn, out, f1 = distance): 0 unless the distance is above the constant at 003AFC70 and
// the pawn has a body (0x13C8); then out = the body's location (0x54) + its facing (0x1164, or the class data's 0x414
// -> 0x84C in forms 1/2/3/6 when bit 0x8 of its 0x47C is set) normalised (frsqrte and three Newton steps; with no
// height, from the angle of 00A8B0E4 and the two halves of 00A8BAF4) times the distance; 1. Steps as the lifted code.
// D3ALSO 00A8B0E4 00A8BAF4
#include "cpu/decomp.h"
#include "d3/rsqrt_newton.h"

template <class M> void d3_PawnPointAhead(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const double dist = ctx->fpr[1];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double c0 = f(0x003AFC70);
    ctx->gpr[3] = 0;
    if (dist < c0 || dist == c0) return;
    uint32_t t = M::r32(s + 0x13C8);
    if (!t) return;
    double px = f(t + 0x54), py = f(t + 0x58), pz = f(t + 0x5C);
    d3_wf<M>(out, (float)px);
    d3_wf<M>(out + 4, (float)py);
    d3_wf<M>(out + 8, (float)pz);
    t = M::r32(s + 0x13C8);
    const uint32_t cls = M::r32(s + 0x460);
    uint32_t r3 = cls, dir = t + 0x1164;
    if (M::r32(cls + 0x47C) >> 3 & 1) {
        const uint32_t b = M::r8(t + 0x5E0);
        if (b == 1 || b == 2 || b == 3 || b == 6) {
            r3 = M::r32(cls + 0x414);
            dir = r3 + 0x84C;
        }
    }
    double x = f(dir), y = f(dir + 4), z = f(dir + 8);
    const double len2 = madds(z, z, madds(x, x, muls(y, y)));
    if (!(len2 < f(0x003AFC74) || len2 == f(0x003AFC74))) {
        if (z != c0) {
            const double inv = rsqrt_newton::three(len2, f(0x003AFC78), f(0x003AFC7C));
            x = muls(x, inv);
            y = muls(y, inv);
            z = muls(z, inv);
        } else {
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0xA0;
            ctx->gpr[3] = r3;
            ctx->fpr[1] = y;
            ctx->fpr[2] = x;
            D3_CALL(M, ctx, 00A8B0E4);
            const double ang = ctx->fpr[1];
            ctx->gpr[4] = 1;
            D3_CALL(M, ctx, 00A8BAF4);
            x = ctx->fpr[1];
            ctx->fpr[1] = ang;
            ctx->gpr[4] = 0;
            D3_CALL(M, ctx, 00A8BAF4);
            y = ctx->fpr[1];
            ctx->gpr[1] = sp;
            px = f(out);
            py = f(out + 4);
            pz = f(out + 8);
        }
    }
    const double ox = madds(x, dist, px);
    d3_wf<M>(out, (float)ox);
    d3_wf<M>(out + 4, (float)madds(y, dist, py));
    d3_wf<M>(out + 8, (float)madds(z, dist, pz));
    ctx->gpr[3] = 1;
    ctx->fpr[1] = ox;   // f1 = the point's x (on the early exits, the distance as it came in)
}
template void d3_PawnPointAhead<MemDirect>(ppu_context*);
template void d3_PawnPointAhead<MemOverlay>(ppu_context*);
