// D3FN 006E73E8 DrawAndReleaseCommand ret=r3 depth=2 state=wip
// vt_016C70D0 slot 0x8, a render command's Execute (command): 005F6DE8 (object (4), object + 0x1A0, 0xC, 0x10, top bit
// of 0x8, f1 = 0x14); with flag 8 of 0x18 the object is then torn down: its ref-counted 0x190 released (slot 1 at 0),
// the 20-byte entries of 0x180 and the 80-byte ones of 0x88 (inline at 0x38 when 0; each with a ref-counted 0x24 and an
// array at 0x14) emptied, the arrays at 0x180, 0x160 (counts 0x170/74), 0x88, 0x24, 0x18, 0xC and 0 freed (00010230)
// and the object itself. Returns the command's size, 28.
// D3ALSO 005F6DE8 00010230
#include "cpu/decomp.h"

template <class M> void d3_DrawAndReleaseCommand(ppu_context* ctx)
{
    const uint32_t cmd = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xB0;
    const uint32_t obj = M::r32(cmd + 4);
    ctx->gpr[3] = obj;
    ctx->gpr[4] = obj + 0x1A0;
    ctx->gpr[5] = M::r32(cmd + 0xC);
    ctx->gpr[6] = M::r32(cmd + 0x10);
    ctx->gpr[7] = M::r32(cmd + 8) >> 31;
    ctx->fpr[1] = (double)d3_rf<M>(cmd + 0x14);
    D3_CALL(M, ctx, 005F6DE8);
    const uint32_t o = M::r32(cmd + 4);
    if ((M::r32(cmd + 0x18) & 8) && o) {
        const auto release = [&](uint32_t p) {
            if (!p) return;
            const uint32_t n = M::r32(p + 4) - 1;
            M::w32(p + 4, n);
            if (n) return;
            const uint32_t code = M::r32(M::r32(M::r32(p) + 4));
            ctx->gpr[3] = p;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        };
        const auto free_block = [&](uint32_t d) {
            ctx->gpr[3] = d;
            D3_CALL(M, ctx, 00010230);
        };
        const auto empty = [&](uint32_t data, uint32_t count, uint32_t max) {
            const uint32_t d = M::r32(data);
            M::w32(max, 0);
            M::w32(count, 0);
            if (!d) return;
            free_block(d);
            M::w32(data, 0);
        };
        release(M::r32(o + 0x190));
        const int32_t n1 = (int32_t)M::r32(o + 0x184);
        for (int32_t i = 0; i < n1; i++) {
            const uint32_t e = M::r32(o + 0x180) + (uint32_t)i * 20u;
            empty(e, e + 4, e + 8);
        }
        empty(o + 0x180, o + 0x184, o + 0x188);
        empty(o + 0x160, o + 0x170, o + 0x174);
        const int32_t n2 = (int32_t)M::r32(o + 0x8C);
        for (int32_t i = 0; i < n2; i++) {
            const uint32_t b = M::r32(o + 0x88), e = (b ? b : o + 0x38) + (uint32_t)i * 80u;
            release(M::r32(e + 0x24));
            empty(e + 0x14, e + 0x18, e + 0x1C);
        }
        empty(o + 0x88, o + 0x8C, o + 0x90);
        empty(o + 0x24, o + 0x28, o + 0x2C);
        empty(o + 0x18, o + 0x1C, o + 0x20);
        empty(o + 0xC, o + 0x10, o + 0x14);
        empty(o, o + 4, o + 8);
        free_block(o);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 28;
}
template void d3_DrawAndReleaseCommand<MemDirect>(ppu_context*);
template void d3_DrawAndReleaseCommand<MemOverlay>(ppu_context*);
