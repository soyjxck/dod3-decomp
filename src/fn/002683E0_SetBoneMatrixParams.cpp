// D3FN 002683E0 SetBoneMatrixParams ret=none unused=r3 depth=2
// (shader, matrices, parameter) (7 callers): 28 floats packed in the frame at 0x70 from the matrices: { m[0], m[0x30],
// m[0x60], 0 }, then m[0x04..0x20], m[0x34..0x50] and m[0x64..0x80]; set as a vertex shader parameter through
// 008AF3D4 on the shader's 0x30 (register: the parameter's halfword 0; count: its halfword 2, at most 448, nothing
// when 0).
// D3ALSO 008AF3D4
#include "cpu/decomp.h"

template <class M> void d3_SetBoneMatrixParams(ppu_context* ctx)
{
    const uint32_t sh = (uint32_t)ctx->gpr[3], m = (uint32_t)ctx->gpr[4], p = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xE0);
    M::w32(sp + 0x70, M::r32(m));
    M::w32(sp + 0x74, M::r32(m + 0x30));
    M::w32(sp + 0x78, M::r32(m + 0x60));
    M::w32(sp + 0x7C, 0);
    for (uint32_t k = 0; k < 32; k += 4) {
        M::w32(sp + 0x80 + k, M::r32(m + 0x04 + k));
        M::w32(sp + 0xA0 + k, M::r32(m + 0x34 + k));
        M::w32(sp + 0xC0 + k, M::r32(m + 0x64 + k));
    }
    const uint32_t target = M::r32(sh + 0x30), n = M::r16(p + 2);
    if (!n) return;
    ctx->gpr[1] = sp;
    ctx->gpr[3] = target;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = M::r16(p);
    ctx->gpr[6] = n < 448 ? n : 448;
    ctx->gpr[7] = (uint64_t)sp + 0x70;
    ctx->gpr[8] = ~0ull;
    D3_CALL(M, ctx, 008AF3D4);
    ctx->gpr[1] = entry;
}
template void d3_SetBoneMatrixParams<MemDirect>(ppu_context*);
template void d3_SetBoneMatrixParams<MemOverlay>(ppu_context*);
