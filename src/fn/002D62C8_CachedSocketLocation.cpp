// D3FN 002D62C8 CachedSocketLocation ret=none unused=f1
// (out, cache) (27 callers): a location relative to a component, cached. Without a component (cache 0) out = the offset
// (cache 4). Otherwise, when the component's location (0x54) and rotation (0x60, three ints) still match the cached
// ones (0x10, 0x1C; floats compared, NaN never matching), out = the cached result (0x28). Else both are stored again
// and the result recomputed: the offset turned by the rotation (the engine's sine table at 019AD65C) plus the vector
// at 01A0C494, plus the location, in the original's order of fused steps (PPC NaN rules).
#include "d3/ppc_fp.h"

template <class M> void d3_CachedSocketLocation(ppu_context* ctx)
{
    using P = fp::Ppc;
    const uint32_t out = (uint32_t)ctx->gpr[3], k = (uint32_t)ctx->gpr[4];
    const uint32_t c = M::r32(k);
    if (!c) {
        for (uint32_t i = 0; i < 12; i += 4) M::w32(out + i, M::r32(k + 4 + i));
        return;
    }
    bool same = d3_rf<M>(k + 0x10) == d3_rf<M>(c + 0x54) && d3_rf<M>(k + 0x14) == d3_rf<M>(c + 0x58) &&
                d3_rf<M>(k + 0x18) == d3_rf<M>(c + 0x5C);
    same = same && M::r32(k + 0x1C) == M::r32(c + 0x60) && M::r32(k + 0x20) == M::r32(c + 0x64) &&
           M::r32(k + 0x24) == M::r32(c + 0x68);
    if (!same) {
        const float x = d3_rf<M>(c + 0x54), y = d3_rf<M>(c + 0x58), z = d3_rf<M>(c + 0x5C);
        M::w32(k + 0x10, M::r32(c + 0x54));
        M::w32(k + 0x14, M::r32(c + 0x58));
        M::w32(k + 0x18, M::r32(c + 0x5C));
        const uint32_t pitch = M::r32(c + 0x60), yaw = M::r32(c + 0x64), roll = M::r32(c + 0x68);
        M::w32(k + 0x1C, pitch);
        M::w32(k + 0x20, yaw);
        M::w32(k + 0x24, roll);
        const auto t = [](uint32_t angle) { return d3_rf<M>(0x019AD65C + (angle & 0xFFFC)); };
        const float sr = t(roll), cr = t(roll + 16384), cp = t(pitch + 16384), sp = t(pitch), sy = t(yaw), cy = t(yaw + 16384);
        const float lx = d3_rf<M>(k + 4), ly = d3_rf<M>(k + 8), lz = d3_rf<M>(k + 0xC);
        const float gx = d3_rf<M>(0x01A0C494), gy = d3_rf<M>(0x01A0C498), gz = d3_rf<M>(0x01A0C49C);
        const float f7a = P::mul(P::mul(cp, sr), ly);
        const float f0 = P::mul(sp, sr), f10a = P::mul(cr, sp);
        const float f13a = P::mul(sr, sy), f29 = P::mul(cp, cy), f28 = P::mul(cr, sy), f25 = P::mul(f10a, sy);
        const float f24 = P::mul(cp, sy), f27 = P::mul(cr, cy), f5a = P::mul(cp, cr);
        const float f10 = P::nmadd(f10a, cy, f13a);
        const float f13 = P::madd(lx, f29, gx);
        const float f31 = P::msub(f0, cy, f28);
        const float f1a = P::msub(cy, sr, f25);
        const float f12 = P::madd(lx, f24, gy);
        const float f11 = P::madd(f0, sy, f27);
        const float f6a = P::madd(lx, sp, -f7a);
        const float f7 = P::madd(lz, f10, f13);
        const float f1 = P::madd(lz, f1a, f12);
        const float f5 = P::madd(lz, f5a, f6a);
        const float f6 = P::madd(ly, f31, f7);
        const float f7b = P::madd(ly, f11, f1);
        d3_wf<M>(k + 0x28, P::add(x, f6));
        d3_wf<M>(k + 0x2C, P::add(y, f7b));
        d3_wf<M>(k + 0x30, P::add(z, P::add(f5, gz)));
    }
    for (uint32_t i = 0; i < 12; i += 4) M::w32(out + i, M::r32(k + 0x28 + i));
}
template void d3_CachedSocketLocation<MemDirect>(ppu_context*);
template void d3_CachedSocketLocation<MemOverlay>(ppu_context*);
