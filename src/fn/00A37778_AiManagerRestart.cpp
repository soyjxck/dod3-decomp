// D3FN 00A37778 AiManagerRestart ret=r3 depth=2 state=wip
// ASqex03AIManager slot 0x194 (manager, f1): 0x1F0 = -1, AActor's slot 0x194 (003D2140; manager, -1, f1), flags
// 0x40000000 and 0x20000000 of 0x1D8 cleared, 00018EF0 (manager, the new flags, 0), then slot 0x3AC (manager, f1 times
// the constant at 00A37770, fmuls). Returns what 003D2140 gave.
// D3ALSO 003D2140 00018EF0
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_AiManagerRestart(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const double t = ctx->fpr[1];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[4] = ~0ull;
    M::w32(s + 0x1F0, 0xFFFFFFFFu);
    D3_CALL(M, ctx, 003D2140);
    const uint64_t r = ctx->gpr[3];
    const double t2 = ppud::muls(t, (double)d3_rf<M>(0x00A37770));
    const uint32_t fl = M::r32(s + 0x1D8) & ~0x60000000u;
    M::w32(s + 0x1D8, fl);
    ctx->gpr[3] = s;
    ctx->gpr[4] = fl;
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 00018EF0);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x3AC));
    ctx->gpr[3] = s;
    ctx->gpr[4] = code;
    ctx->fpr[1] = t2;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = r;
}
template void d3_AiManagerRestart<MemDirect>(ppu_context*);
template void d3_AiManagerRestart<MemOverlay>(ppu_context*);
