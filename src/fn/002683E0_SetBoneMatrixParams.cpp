// D3FN 002683E0 SetBoneMatrixParams ret=f1 unused=r3 depth=2
// (shader, matrices, parameter) (7 callers): 28 floats packed in the frame at 0x70 from the matrices: { m[0], m[0x30],
// m[0x60], 0 }, then m[0x04..0x20], m[0x34..0x50] and m[0x64..0x80]; set as a vertex shader parameter through
// 008AF3D4 on the shader's 0x30 (register: the parameter's halfword 0; count: its halfword 2, at most 448, nothing
// when 0). f1: the original copies the floats through f1 and f2, so with no call it holds m[0x50], the last one
// through f1; 008AF3D4 copies its words through f1 too (ceil(count / 4) of them, from the frame at 0x70), so after the
// call it holds the last of those, read back here from the frame since 008AF3D4's own body leaves f1 alone.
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
    if (!n) {
        ctx->fpr[1] = (double)d3_rf<M>(m + 0x50);
        return;
    }
    const uint32_t count = n < 448 ? n : 448;
    ctx->gpr[1] = sp;
    ctx->gpr[3] = target;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = M::r16(p);
    ctx->gpr[6] = count;
    ctx->gpr[7] = (uint64_t)sp + 0x70;
    ctx->gpr[8] = ~0ull;
    D3_CALL(M, ctx, 008AF3D4);
    ctx->gpr[1] = entry;
    ctx->fpr[1] = (double)d3_rf<M>(sp + 0x70 + ((count + 3) & ~3u) - 4);
}
template void d3_SetBoneMatrixParams<MemDirect>(ppu_context*);
template void d3_SetBoneMatrixParams<MemOverlay>(ppu_context*);
