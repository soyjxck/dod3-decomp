// D3FN 008B4C60 SetupDynamicStream ret=none depth=2 state=wip
// (draw) (9 callers, render thread): vertices = the buffer's (0xE4) 0x88, at most its 0xEC when that is not negative;
// space for vertices * 4 * the stride (0xE8) taken through 008B0F60 (the device's 0x24C) and kept with the counts at
// 0199E794..A8 (3 at 0199E7A4); the buffer's slot 0x44 (that space, 0, the 0x9C of the draw's 0xB0 or the draw);
// then 008B4038.
// D3ALSO 008B0F60 008B4038
#include "cpu/decomp.h"

template <class M> void d3_SetupDynamicStream(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t buf = M::r32(s + 0xE4), stride = M::r16(s + 0xE8);
    uint32_t n = M::r32(buf + 0x88);
    const int32_t cap = (int32_t)M::r32(buf + 0xEC);
    if (cap >= 0 && (int32_t)n > cap) n = (uint32_t)cap;
    const uint32_t q = n << 2;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    ctx->gpr[3] = M::r32(M::r32(0x0199E594) + 0x24C);
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(q * stride);
    D3_CALL(M, ctx, 008B0F60);
    const uint32_t p = (uint32_t)ctx->gpr[3];
    M::w32(0x0199E794, p);
    M::w32(0x0199E7A4, 3);
    M::w32(0x0199E7A8, n);
    M::w32(0x0199E798, q);
    M::w32(0x0199E79C, stride);
    const uint32_t b0 = M::r32(s + 0xB0), code = M::r32(M::r32(M::r32(buf) + 0x44));
    ctx->gpr[3] = buf;
    ctx->gpr[4] = p;
    ctx->gpr[5] = 0;
    ctx->gpr[6] = M::r32((b0 ? b0 : s) + 0x9C);
    ctx->gpr[7] = code;
    d3_icall<M>(ctx, code);
    D3_CALL(M, ctx, 008B4038);
    ctx->gpr[1] = sp;
}
template void d3_SetupDynamicStream<MemDirect>(ppu_context*);
template void d3_SetupDynamicStream<MemOverlay>(ppu_context*);
