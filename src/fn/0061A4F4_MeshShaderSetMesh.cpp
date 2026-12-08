// D3FN 0061A4F4 MeshShaderSetMesh ret=none depth=2 state=wip
// (policy, mesh, a, b, c, d, e) (2 callers, render thread): the vertex shader's (0x18) vertex factory parameters (0x64)
// get their slot 0x14 (shader, b, c, mesh); 01216C28 (shader + 0x6C, &shader's 0x2C in the frame at 0x70, a, b, c,
// mesh); 00188090 (shader + 0xA4, shader, mesh + 0x174); then 00604D48 with the arguments as they came. The original's
// call of the empty 00018EF0 is left out.
// D3ALSO 01216C28 00188090 00604D48
#include "cpu/decomp.h"

template <class M> void d3_MeshShaderSetMesh(ppu_context* ctx)
{
    const uint64_t pol = ctx->gpr[3], mesh = ctx->gpr[4], a = ctx->gpr[5], b = ctx->gpr[6], c = ctx->gpr[7];
    const uint64_t d = ctx->gpr[8], e = ctx->gpr[9];
    const uint32_t vs = M::r32((uint32_t)pol + 0x18);
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xC0);
    ctx->gpr[1] = fr;
    const uint32_t vf = M::r32(vs + 0x64);
    if (vf) {
        const uint32_t code = M::r32(M::r32(M::r32(vf) + 0x14));
        ctx->gpr[3] = vf;
        ctx->gpr[4] = vs;
        ctx->gpr[5] = b;
        ctx->gpr[6] = c;
        ctx->gpr[7] = mesh;
        ctx->gpr[8] = code;
        d3_icall<M>(ctx, code);
    }
    M::w32(fr + 0x70, M::r32(vs + 0x2C));
    ctx->gpr[3] = vs + 0x6C;
    ctx->gpr[4] = fr + 0x70;
    ctx->gpr[5] = a;
    ctx->gpr[6] = b;
    ctx->gpr[7] = c;
    ctx->gpr[8] = mesh;
    D3_CALL(M, ctx, 01216C28);
    ctx->gpr[3] = vs + 0xA4;
    ctx->gpr[4] = vs;
    ctx->gpr[5] = (uint32_t)mesh + 0x174;
    D3_CALL(M, ctx, 00188090);
    ctx->gpr[3] = pol;
    ctx->gpr[4] = mesh;
    ctx->gpr[5] = a;
    ctx->gpr[6] = b;
    ctx->gpr[7] = c;
    ctx->gpr[8] = d;
    ctx->gpr[9] = e;
    D3_CALL(M, ctx, 00604D48);
    ctx->gpr[1] = sp;
}
template void d3_MeshShaderSetMesh<MemDirect>(ppu_context*);
template void d3_MeshShaderSetMesh<MemOverlay>(ppu_context*);
