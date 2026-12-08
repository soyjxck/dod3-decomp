// D3FN 0120FE80 SetPixelParamsPow ret=f1 depth=2 state=wip
// (parameters, info, -, mode, f1 = value) (1 caller, render thread): the value kept in the frame at 0x80; with a
// texture parameter (0x66) the info's 0x20 = the double at 019BD690 and 008B5308 (shader 0x30, 0x64, 0, info's 0x18,
// 0x14, 0, f1..f3 = the constants c0, c1, c1 at 0120F210; a ninth argument 0 at 0x70); then pixel shader values through
// 008AF3D4 (shader 0x30, 0, register, count, the frame vector, -1): 0x68 (count 0x6A, at most 16) { c0 or c2 with the
// info's 0x3C, 0, 0, 0 }, 0x6C (0x6E) { c0/c2, 0, 0, c2/c0 swapped with 0x3C }, 0x70 (0x72, at most 4) the value. powf
// (00A8BE80) of c3 and the float of 01A12AD0 is asked twice as the original does; returns c2 for modes 4 and 5, else
// that power. (The original's calls of the empty 00018EF0 are left out.)
// D3ALSO 008B5308 008AF3D4 00A8BE80
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_SetPixelParamsPow(ppu_context* ctx)
{
    using namespace ppud;
    const uint32_t s = (uint32_t)ctx->gpr[3], info = (uint32_t)ctx->gpr[4], mode = (uint32_t)ctx->gpr[6];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xD0);
    const auto c = [](uint32_t k) { return (double)d3_rf<M>(0x0120F210u + 4u * k); };
    d3_wf<M>(fr + 0x80, (float)ctx->fpr[1]);
    ctx->gpr[1] = fr;
    if (M::r16(s + 0x66)) {
        M::w64(info + 0x20, M::r64(0x019BD690));
        const uint32_t t = M::r32(info + 0x14);
        M::w64(fr + 0x70, 0);
        ctx->gpr[3] = M::r32(s + 0x30);
        ctx->gpr[4] = M::r16(s + 0x64);
        ctx->gpr[5] = 0;
        ctx->gpr[6] = M::r32(info + 0x18);
        ctx->gpr[7] = t;
        ctx->gpr[8] = 0;
        ctx->gpr[9] = t;
        ctx->fpr[1] = c(0);
        ctx->fpr[2] = c(1);
        ctx->fpr[3] = c(1);
        D3_CALL(M, ctx, 008B5308);
    }
    const auto values = [&](uint32_t reg_at, uint32_t count_at, uint32_t most, uint32_t vec) {
        uint32_t n = M::r16(s + count_at);
        if ((int32_t)n >= (int32_t)most) n = most;
        else if ((int32_t)n <= 0) return;
        ctx->gpr[3] = M::r32(s + 0x30);
        ctx->gpr[4] = 0;
        ctx->gpr[5] = M::r16(s + reg_at);
        ctx->gpr[6] = n;
        ctx->gpr[7] = vec;
        ctx->gpr[8] = ~0ull;
        D3_CALL(M, ctx, 008AF3D4);
    };
    const bool swap = M::r32(info + 0x3C) != 0;
    d3_wf<M>(fr + 0x84, (float)(swap ? c(2) : c(0)));
    M::w32(fr + 0x88, 0);
    M::w32(fr + 0x8C, 0);
    M::w32(fr + 0x90, 0);
    values(0x68, 0x6A, 16, fr + 0x84);
    const bool swap2 = M::r32(info + 0x3C) != 0;
    d3_wf<M>(fr + 0x84, (float)(swap2 ? c(2) : c(0)));
    M::w32(fr + 0x88, 0);
    M::w32(fr + 0x8C, 0);
    d3_wf<M>(fr + 0x90, (float)(swap2 ? c(0) : c(2)));
    values(0x6C, 0x6E, 16, fr + 0x84);
    const auto power = [&] {
        ctx->fpr[1] = c(3);
        ctx->fpr[2] = single((double)(int32_t)M::r32(0x01A12AD0));
        D3_CALL(M, ctx, 00A8BE80);
        return ctx->fpr[1];
    };
    power();
    values(0x70, 0x72, 4, fr + 0x80);
    const double r = (mode == 4 || mode == 5) ? c(2) : power();
    ctx->gpr[1] = sp;
    ctx->fpr[1] = r;
}
template void d3_SetPixelParamsPow<MemDirect>(ppu_context*);
template void d3_SetPixelParamsPow<MemOverlay>(ppu_context*);
