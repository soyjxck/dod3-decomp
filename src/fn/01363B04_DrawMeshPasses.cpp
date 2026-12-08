// D3FN 01363B04 DrawMeshPasses ret=r3 depth=2 state=wip
// vt_016D3788 slot 0x1C (factory, mesh) (render thread): 0 unless the mesh's pass bits (0xD8 >> 18 & 7) are the
// factory's 0xC. Two passes when the material (the mesh's 0xF4 slot 0) says so (slot 0x20), its blend mode (slot 0xF0)
// is not 1 or 2, flag 0x08000000 of the factory's 0x1BC is clear and slot 0x24 agrees; else one. Each pass, from the
// last down, is 00766EEC (0x8, the 64-bit pair 0x10/0x14 (also kept in the frame at 0x38), mesh, pass, top bit of
// 0x1BC, 0x18, 0x1C) with its answer's bit 0 raised into 0x40000000 of 0x1BC. Returns the sum of the answers.
// D3ALSO 00766EEC
#include "cpu/decomp.h"

template <class M> void d3_DrawMeshPasses(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], mesh = (uint32_t)ctx->gpr[4];
    if ((M::r32(mesh + 0xD8) >> 18 & 7) != M::r32(s + 0xC)) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xA0);
    ctx->gpr[1] = fr;
    const auto vcall = [&](uint32_t obj, uint32_t slot) {
        const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
        ctx->gpr[3] = obj;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    };
    const uint32_t mat = vcall(M::r32(mesh + 0xF4), 0);
    const uint32_t blend = vcall(mat, 0xF0);
    uint32_t pass = 0;
    if (vcall(mat, 0x20) && blend != 1 && blend != 2 && !(M::r32(s + 0x1BC) >> 27 & 1) && vcall(mat, 0x24)) pass = 1;
    uint64_t sum = 0;
    for (;;) {
        const uint32_t a = M::r32(s + 0x10), b = M::r32(s + 0x14);
        M::w32(fr + 0x38, a);
        M::w32(fr + 0x3C, b);
        ctx->gpr[3] = M::r32(s + 8);
        ctx->gpr[4] = (uint64_t)a << 32 | b;
        ctx->gpr[5] = mesh;
        ctx->gpr[6] = pass;
        ctx->gpr[7] = M::r32(s + 0x1BC) >> 31;
        ctx->gpr[8] = M::r32(s + 0x18);
        ctx->gpr[9] = (uint64_t)(int64_t)(int32_t)M::r32(s + 0x1C);
        D3_CALL(M, ctx, 00766EEC);
        const uint32_t r = (uint32_t)ctx->gpr[3];
        M::w32(s + 0x1BC, M::r32(s + 0x1BC) | (r & 1) << 30);
        sum = (uint64_t)(int64_t)(int32_t)((uint32_t)sum + r);
        if ((int32_t)--pass < 0) break;
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = sum;
}
template void d3_DrawMeshPasses<MemDirect>(ppu_context*);
template void d3_DrawMeshPasses<MemOverlay>(ppu_context*);
