// D3FN 003FDCC8 ControllerTick ret=r3,f1 depth=2
// AController::Tick (slot 0x194) (controller, f1 = time, tick type): flag 0x04000000 of 0xAC = bit 0 of the world's
// (0199B880) 0x14C; type 1 ends there. With a role (byte 0x92) slot 0x1D4 (time); for role 3 and type 2 the timer 0x30C
// below the constant c0 at 003FDCBC is renewed (0031D3F4 when 0x14 is 0 or has 0x80000 at 0x2C; then 0x30C += 0x310
// * c1 + 0x310 * c2 * appFrand, the seed at 019BD6A0 stepped as appSRand does) and lowered by the time; a pawn (0x1CC)
// not deleted (0xAC 0x20000000) nor 0x04000000 at 0x200 gets slot 0x3BC; with a pawn slot 0x404. Returns 1. f1 is
// left as the original leaves it: the time, or the new timer (0x30C) after the role 3 step, or what the last slot
// called after those left.
// D3ALSO 0031D3F4
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_ControllerTick(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t c = (uint32_t)ctx->gpr[3];
    const uint32_t type = (uint32_t)ctx->gpr[5];
    const double dt = ctx->fpr[1];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    M::w32(c + 0xAC, (M::r32(c + 0xAC) & ~0x04000000u) | (M::r32(M::r32(0x0199B880) + 0x14C) & 1) << 26);
    if (type == 1) {
        ctx->gpr[3] = 1;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x90);
    ctx->gpr[1] = fr;
    const auto vcall = [&](uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(c) + slot));
        ctx->gpr[3] = c;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    };
    if ((int32_t)M::r8(c + 0x92) >= 1) {
        ctx->fpr[1] = dt;
        vcall(0x1D4);
    }
    if (M::r8(c + 0x92) == 3 && type == 2) {
        double t = f(c + 0x30C);
        const double c0 = f(0x003FDCBC);
        if (!(t > c0 || t == c0)) {
            const uint32_t o = M::r32(c + 0x14);
            if (!o || (M::r32(o + 0x2C) & 0x00080000u)) {
                ctx->gpr[3] = c;
                D3_CALL(M, ctx, 0031D3F4);
            }
            const uint32_t seed = M::r32(0x019BD6A0) * 0x0BB38435u + 0x3619636Bu;
            const uint32_t bits = (seed & 0x007FFFFFu) | 0x3F800000u;
            M::w32(fr + 0x70, bits);
            M::w32(0x019BD6A0, seed);
            const double r = f(fr + 0x70);
            const double frac = subs(r, single((double)f2i64(r)));
            const double add = muls(muls(f(c + 0x310), f(0x003FDCC4)), frac);
            t = adds(madds(f(c + 0x310), f(0x003FDCC0), add), f(c + 0x30C));
        }
        const double nt = subs(t, dt);
        d3_wf<M>(c + 0x30C, (float)nt);
        ctx->fpr[1] = nt;
        const uint32_t pw = M::r32(c + 0x1CC);
        if (pw && !(M::r32(pw + 0xAC) >> 29 & 1) && !(M::r32(pw + 0x200) >> 26 & 1)) vcall(0x3BC);
    }
    if (M::r32(c + 0x1CC)) vcall(0x404);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 1;
}
template void d3_ControllerTick<MemDirect>(ppu_context*);
template void d3_ControllerTick<MemOverlay>(ppu_context*);
