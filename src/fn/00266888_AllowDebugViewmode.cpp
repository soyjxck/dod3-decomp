// D3FN 00266888 AllowDebugViewmode ret=r3 depth=2 state=wip
// (view mode) (18 callers): 0 while any of the bits 2946 of 019BD6C4 is set; the config flag
// Engine.Engine bAllowDebugViewmodesOnConsoles (0199966C) is read once through 00099094 (GConfig 0197FF94, file
// 01980A80; done flag 01999670); with it 1; else 0 for modes 1, 2 and 7 or when 000197C4 answers 2, else 1.
// D3ALSO 00099094 000197C4
#include "cpu/decomp.h"

template <class M> void d3_AllowDebugViewmode(ppu_context* ctx)
{
    const uint32_t mode = (uint32_t)ctx->gpr[3];
    if (M::r32(0x019BD6C4) & 2946u) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    if (!M::r32(0x01999670)) {
        M::w32(0x01999670, 1);
        ctx->gpr[3] = M::r32(0x0197FF94);
        ctx->gpr[4] = 0x015A7DE0;
        ctx->gpr[5] = 0x015BE73C;
        ctx->gpr[6] = 0x0199966C;
        ctx->gpr[7] = 0x01980A80;
        D3_CALL(M, ctx, 00099094);
    }
    uint32_t r = 1;
    if (!M::r32(0x0199966C)) {
        if (mode == 2 || mode == 1 || mode == 7)
            r = 0;
        else {
            ctx->gpr[3] = 0;
            D3_CALL(M, ctx, 000197C4);
            r = (int32_t)ctx->gpr[3] == 2 ? 0 : 1;
        }
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = r;
}
template void d3_AllowDebugViewmode<MemDirect>(ppu_context*);
template void d3_AllowDebugViewmode<MemOverlay>(ppu_context*);
