// D3FN 000E68E8 MatrixRotator ret=r3,f1
// FMatrix::Rotator (&out, matrix) (56 callers): pitch = round(atan2(X.z, sqrt(X.x^2 + X.y^2)) * c * k), yaw =
// round(atan2(X.y, X.x) * c * k) (atan2f 00A8C07C, the rounding 00A8B574; c the float at 000E68D8, k the double at
// 000E68E0); the rotation matrix's Y axis for them with roll 0 (sines from GMath's table at 019AD65C by angle >> 2;
// the roll's sine and cosine read from the table as the original does), and roll = round(atan2(Z . SY, Y . SY) * c
// * k). Stored as words (fctiwz). Every step as the lifted code's. As the original leaves them: r3 = 4 (the yaw's
// offset), f1 = the roll's fctiwz result (the word sign-extended in the register's 64 bits).
// D3ALSO 00A8C07C 00A8B574
#include "cpu/decomp.h"
#include "d3/ppu_double.h"
#include <math.h>
#include <string.h>

template <class M> void d3_MatrixRotator(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t out = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double xy = f(m + 4), xx = f(m), xz = f(m + 8);
    const double yx = f(m + 0x10), yy = f(m + 0x14), yz = f(m + 0x18);
    const double zx = f(m + 0x20), zy = f(m + 0x24), zz = f(m + 0x28);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xF0;
    const double c = f(0x000E68D8);
    double k;
    {
        const uint64_t u = M::r64(0x000E68E0);
        memcpy(&k, &u, 8);
    }
    const auto angle = [&](double a, double b) {
        ctx->fpr[1] = a;
        ctx->fpr[2] = b;
        D3_CALL(M, ctx, 00A8C07C);
        ctx->fpr[1] = single(muls(ctx->fpr[1], c) * k);
        D3_CALL(M, ctx, 00A8B574);
        return ctx->fpr[1];
    };
    const double pitch = angle(xz, (double)sqrtf((float)madds(xx, xx, muls(xy, xy))));
    const double yaw = angle(xy, xx);
    const int32_t pi = f2i32(pitch), yi = f2i32(yaw);
    const uint32_t tab = 0x019AD65C;
    const double sr = f(tab), cr = f(tab + 0x4000);
    const auto t = [&](int32_t a) { return f(tab + ((uint32_t)((a >> 2) << 2) & 0xFFFCu)); };
    // (the original converts yaw first: its r3 holds yaw, r5 pitch)
    const double sp_ = t(pi), cy = t(yi + 16384), sy = t(yi), cp = t(pi + 16384);
    const double a1 = muls(sp_, sr), a6 = muls(cr, cy), a4 = muls(cr, sy);
    const double a3 = muls(cp, sr);
    const double a5 = madds(a1, sy, a6), b1 = msubs(a1, cy, a4);
    const double n2 = -muls(a3, zz), n3 = -muls(a3, yz);
    const double d4 = madds(zx, b1, muls(zy, a5)), d5 = madds(yx, b1, muls(yy, a5));
    const double roll = angle(adds(d4, n2), adds(d5, n3));
    ctx->gpr[1] = sp;
    M::w32(out, (uint32_t)f2i32(pitch));
    M::w32(out + 4, (uint32_t)f2i32(yaw));
    const int64_t ri = (int32_t)f2i32(roll);
    M::w32(out + 8, (uint32_t)ri);
    memcpy(&ctx->fpr[1], &ri, 8);
    ctx->gpr[3] = 4;
}
template void d3_MatrixRotator<MemDirect>(ppu_context*);
template void d3_MatrixRotator<MemOverlay>(ppu_context*);
