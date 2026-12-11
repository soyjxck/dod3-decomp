// D3FN 00728FF8 StepParticleMotion ret=r3,f1
// (emitter, particle, f1 = pull, f2 = dt) (1 caller): unless bit 0x20000000 of the emitter's module (0x10 -> 0x44 ->
// 0x50) is set, when the emitter's moved (0x2C..0x34 against 0xE8..0xF0, squared length above the constant at
// 0008C3F0) the velocity (0x10) is pulled by f1 times the move back; then the old position (0) takes the velocity
// and the velocity becomes velocity + rate (0x30) * dt. Steps as the lifted code computes them.
// r3 is left with 0008C3F0 (the emitter when the bit is set) and f1 with the x put at 0, as the original leaves them.
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_StepParticleMotion(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t e = (uint32_t)ctx->gpr[3], p = (uint32_t)ctx->gpr[4];
    const auto f = [](uint32_t at) { return (double)d3_rf<M>(at); };
    const double k = ctx->fpr[1], dt = ctx->fpr[2];
    const double r0 = f(p + 0x30), r1 = f(p + 0x34), r2 = f(p + 0x38);
    if (!(M::r32(M::r32(M::r32(e + 0x10) + 0x44) + 0x50) >> 29 & 1)) {
        ctx->gpr[3] = 0x0008C3F0;
        const double x = f(e + 0x2C), y = f(e + 0x30), z = f(e + 0x34), ox = f(e + 0xE8), oy = f(e + 0xEC), oz = f(e + 0xF0);
        const double dy = subs(y, oy), dx = subs(x, ox), dz = subs(z, oz);
        const double len = madds(dz, dz, madds(dx, dx, muls(dy, dy)));
        if (!(len < f(0x0008C3F0) || len == f(0x0008C3F0))) {
            const double mx = subs(ox, x), my = subs(oy, y), mz = subs(oz, z);
            const double vx = madds(k, mx, f(p + 0x10)), vy = madds(k, my, f(p + 0x14)), vz = madds(k, mz, f(p + 0x18));
            d3_wf<M>(p + 0x10, (float)vx);
            d3_wf<M>(p + 0x14, (float)vy);
            d3_wf<M>(p + 0x18, (float)vz);
        }
    }
    const double vx = f(p + 0x10), vy = f(p + 0x14), vz = f(p + 0x18);
    const double nx = madds(r0, dt, vx), ny = madds(r1, dt, vy), nz = madds(r2, dt, vz);
    d3_wf<M>(p, (float)vx);
    d3_wf<M>(p + 4, (float)vy);
    d3_wf<M>(p + 8, (float)vz);
    d3_wf<M>(p + 0x10, (float)nx);
    d3_wf<M>(p + 0x14, (float)ny);
    d3_wf<M>(p + 0x18, (float)nz);
    ctx->fpr[1] = vx;
}
template void d3_StepParticleMotion<MemDirect>(ppu_context*);
template void d3_StepParticleMotion<MemOverlay>(ppu_context*);
