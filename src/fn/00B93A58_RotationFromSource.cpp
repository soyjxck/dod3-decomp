// D3FN 00B93A58 RotationFromSource ret=r3 depth=2 state=wip
// (out, node): a 3x3 rotation and a position for the node. With a source object at 0xC: its rotation quaternion
// (vtable slot 8, into this frame) made into the matrix (1 - 2(y^2 + z^2) and so on, the TOC's constants 1 and -2, the
// last step of each sum fused), and its position (slot 4); without one, the node's own matrix (0x34) and position
// (0x58). The calls go through descriptors with their own TOC, restored after each. Returns out.
#include "d3/vec3_exact.h"

namespace {
using d3v::fma1;
}

template <class M> void d3_RotationFromSource(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], node = (uint32_t)ctx->gpr[4];
    const uint64_t entry = ctx->gpr[1], toc = ctx->gpr[2];
    const uint32_t sp = (uint32_t)(entry - 0xD0);
    const uint32_t src = M::r32(node + 0xC);
    if (!src) {
        for (uint32_t k = 0; k < 0x24; k += 4) M::w32(out + k, M::r32(node + 0x34 + k));
        for (uint32_t k = 0; k < 12; k += 4) M::w32(out + 0x24 + k, M::r32(node + 0x58 + k));
        ctx->gpr[3] = out;
        return;
    }
    const auto call = [&](uint32_t obj, uint32_t slot, uint32_t into) {
        const uint32_t desc = M::r32(M::r32(obj) + slot);
        ctx->gpr[1] = entry - 0xD0;
        ctx->gpr[2] = M::r32(desc + 4);
        ctx->gpr[3] = into;
        ctx->gpr[4] = obj;
        d3_icall<M>(ctx, M::r32(desc));
        ctx->gpr[1] = entry;
        ctx->gpr[2] = toc;
    };
    call(src, 8, sp + 0x7C);
    const float x = d3_rf<M>(sp + 0x7C), y = d3_rf<M>(sp + 0x80), z = d3_rf<M>(sp + 0x84), w = d3_rf<M>(sp + 0x88);
    const float one = d3_rf<M>((uint32_t)(toc - 0x5C2C)), m2 = d3_rf<M>((uint32_t)(toc - 0x5BD8));
    const float yy = y * y, xy = x * y, yz = y * z, wx = w * x, wz = w * z, zz = z * z, wy = w * y, xz = x * z, xx = x * x;
    const float m[9] = {
        fma1(yy + zz, m2, one), fma1(wz, m2, xy + xy), (xz + wy) + (xz + wy),
        (xy + wz) + (xy + wz), fma1(zz + xx, m2, one), fma1(wx, m2, yz + yz),
        fma1(wy, m2, xz + xz), (yz + wx) + (yz + wx), fma1(yy + xx, m2, one),
    };
    call(M::r32(node + 0xC), 4, sp + 0x70);
    for (uint32_t k = 0; k < 9; k++) d3_wf<M>(out + 4 * k, m[k]);
    for (uint32_t k = 0; k < 12; k += 4) M::w32(out + 0x24 + k, M::r32(sp + 0x70 + k));
    ctx->gpr[3] = out;
}
template void d3_RotationFromSource<MemDirect>(ppu_context*);
template void d3_RotationFromSource<MemOverlay>(ppu_context*);
