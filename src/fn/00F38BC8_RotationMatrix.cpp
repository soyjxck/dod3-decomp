// D3FN 00F38BC8 RotationMatrix ret=f1
// FRotationMatrix(out, rotator): the 4x4 matrix of a rotator (pitch, yaw, roll in 16-bit turns), sines and cosines from
// the engine's table (16384 floats at 019AD65C, a quarter turn is 16384), origin row from the vector at 01A0C494, w 1.
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
enum : uint32_t { kSinTable = 0x019AD65C, kOrigin = 0x01A0C494 };
template <class M> inline float table(uint32_t a) { return d3_rf<M>(kSinTable + ((a >> 2 & 0x3FFF) << 2)); }
}  // namespace

template <class M> void d3_RotationMatrix(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], rot = (uint32_t)ctx->gpr[4];
    const uint32_t roll = M::r32(rot + 8), pitch = M::r32(rot), yaw = M::r32(rot + 4);
    const float sp = table<M>(pitch), cp = table<M>(pitch + 16384u);
    const float sy = table<M>(yaw), cy = table<M>(yaw + 16384u);
    const float sr = table<M>(roll), cr = table<M>(roll + 16384u);
    const float cr_sp = cr * sp, sp_sr = sp * sr;
    d3_wf<M>(out + 0x00, cp * cy);
    d3_wf<M>(out + 0x04, cp * sy);
    d3_wf<M>(out + 0x08, sp);
    M::w32(out + 0x0C, 0);
    d3_wf<M>(out + 0x10, fma1(sp_sr, cy, -(cr * sy)));
    d3_wf<M>(out + 0x14, fma1(sp_sr, sy, cr * cy));
    d3_wf<M>(out + 0x18, -(cp * sr));
    M::w32(out + 0x1C, 0);
    d3_wf<M>(out + 0x20, -fma1(cr_sp, cy, sr * sy));
    d3_wf<M>(out + 0x24, fma1(cy, sr, -(cr_sp * sy)));
    d3_wf<M>(out + 0x28, cp * cr);
    M::w32(out + 0x2C, 0);
    M::w32(out + 0x30, M::r32(kOrigin));
    M::w32(out + 0x34, M::r32(kOrigin + 4));
    M::w32(out + 0x38, M::r32(kOrigin + 8));
    M::w32(out + 0x3C, 0x3F800000u);
    // Called through pointers, so hand back what the original leaves in f1: the origin's z it loaded last.
    ctx->fpr[1] = d3_rf<M>(kOrigin + 8);
}
template void d3_RotationMatrix<MemDirect>(ppu_context*);
template void d3_RotationMatrix<MemOverlay>(ppu_context*);
