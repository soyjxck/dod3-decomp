// D3FN 006C4E94 SingletonGet ret=r3 depth=2 state=wip
// (4 callers): the object at 0199BE84, made on first use: 64 bytes from 000107DC (64, 8) with ten words cleared,
// stored there, and its 0x3C cleared (at 0x3C itself when the allocation failed, as the original does).
// D3ALSO 000107DC
#include "cpu/decomp.h"

template <class M> void d3_SingletonGet(ppu_context* ctx)
{
    uint32_t p = M::r32(0x0199BE84);
    if (p) {
        ctx->gpr[3] = p;
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = 64;
    ctx->gpr[4] = 8;
    D3_CALL(M, ctx, 000107DC);
    ctx->gpr[1] = sp;
    p = (uint32_t)ctx->gpr[3];
    if (p) {
        static const uint8_t kZero[] = { 0x0, 0x4, 0x8, 0x1C, 0x24, 0x20, 0x28, 0x2C, 0x34, 0x38 };
        for (const uint8_t k : kZero) M::w32(p + k, 0);
    }
    M::w32(0x0199BE84, p);
    M::w32(p + 0x3C, 0);
    ctx->gpr[3] = p;
}
template void d3_SingletonGet<MemDirect>(ppu_context*);
template void d3_SingletonGet<MemOverlay>(ppu_context*);
