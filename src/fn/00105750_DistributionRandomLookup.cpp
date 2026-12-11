// D3FN 00105750 DistributionRandomLookup ret=r3,f1
// (lookup table, -, out, random stream, f1 = time) (1 caller): a uniform distribution's value from its lookup table
// (values 4, count 8, values per entry byte 3, time scale 0x10, bias 0x14): the time made an index (fctiwz, at least
// 0) and a fraction, the two entries around it (each clamped to the last) interpolated for their min and max, and
// those mixed by a random fraction: the next value of the stream (or of the game's generator at 019BD6A0 without one;
// x * 0x0BB38435 + 0x3619636B, its low 23 bits as a float in [1, 2)), less its whole part. Every step as the lifted
// code computes it (d3/ppu_double.h). As the original leaves them: r3 = the address of the upper entry (b), f1 = the
// value stored.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_DistributionRandomLookup(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t t = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5], stream = (uint32_t)ctx->gpr[6];
    const uint32_t seed_at = stream ? stream : 0x019BD6A0;
    const uint32_t seed = M::r32(seed_at) * 0x0BB38435u + 0x3619636Bu;
    M::w32(seed_at, seed);
    const uint32_t bits = (seed & 0x007FFFFFu) | 0x3F800000u;
    float rf;
    memcpy(&rf, &bits, 4);
    const double r = (double)rf;
    double x = subs(ctx->fpr[1], (double)d3_rf<M>(t + 0x14));
    x = muls(x, (double)d3_rf<M>(t + 0x10));
    x = x >= 0.0 ? x : (double)d3_rf<M>(0x0008B6F0);
    const double rfrac = subs(r, single((double)(int64_t)trunc(r)));
    const uint32_t stride = M::r8(t + 3), last = M::r32(t + 8) - stride;
    const uint32_t i0 = (uint32_t)f2i32(x) * stride + 2, i1 = i0 + stride;
    const uint32_t a = M::r32(t + 4) + ((i0 > last ? last : i0) << 2), b = M::r32(t + 4) + ((i1 > last ? last : i1) << 2);
    const int64_t wi = x != x ? INT64_MIN : x >= 9223372036854775807.0 ? INT64_MAX
                     : x <= -9223372036854775808.0 ? INT64_MIN : (int64_t)trunc(x);    // fctidz
    const double whole = (double)wi;                                                   // fcfid
    const double alpha = subs(x, single(whole));
    const double a0 = (double)d3_rf<M>(a), a1 = (double)d3_rf<M>(a + 4), b0 = (double)d3_rf<M>(b), b1 = (double)d3_rf<M>(b + 4);
    const double lo = madds(alpha, subs(b0, a0), a0), hi = madds(alpha, subs(b1, a1), a1);
    const double v = madds(subs(hi, lo), rfrac, lo);
    d3_wf<M>(out, (float)v);
    ctx->gpr[3] = b;
    ctx->fpr[1] = v;
}
template void d3_DistributionRandomLookup<MemDirect>(ppu_context*);
template void d3_DistributionRandomLookup<MemOverlay>(ppu_context*);
