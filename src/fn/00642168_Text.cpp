// D3FN 00642168 TextWrapped ret=r3 unused=f1 depth=3
// D3FN 006424A4 TextLength ret=r3 unused=f1 depth=3
// D3FN 00641608 TextLines ret=none unused=r3,f1 depth=3
// D3FN 005FB040 TextDrawString ret=r3 unused=f1 depth=3
// D3ALSO 000C4800 003FA928 003FA948 003FC704 003FC7D4
// The canvas's text (src/d3/text.h): a text drawn in lines, its size, the lines themselves (FString, width, height), and
// one line's letters. The HUD's scripts draw and measure texts every frame.
// 00641608: r3, f1 stay unused=: the original's are text::wrap's loop scratch (the letter, count or width that ends it).
// The functions the headers call, for try.py: D3_CALL(M, ctx, 0001028C) D3_CALL(M, ctx, 00010230) D3_CALL(M, ctx, 000107DC)
//   D3_CALL(M, ctx, 00019594) D3_CALL(M, ctx, 005F8DE4) D3_CALL(M, ctx, 01210F34)
#include "d3/text.h"

template <class M> void d3_TextWrapped(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t s = (uint32_t)sp;
    const int32_t n = text::wrapped<M>(ctx, s, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7],
                                       (float)ctx->fpr[1], (float)ctx->fpr[2], M::r32(s + 0x74), M::r32(s + 0x7C));
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)(int64_t)n;
}

template <class M> void d3_TextLength(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const int32_t n = text::measure<M>(ctx, (uint32_t)sp, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (float)ctx->fpr[1], (float)ctx->fpr[2],
                                       (uint32_t)ctx->gpr[7], (uint32_t)ctx->gpr[8], (uint32_t)ctx->gpr[9], ctx->gpr[10]);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)(int64_t)n;
}

template <class M> void d3_TextLines(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t s = (uint32_t)sp, at = (uint32_t)ctx->gpr[3], str = (uint32_t)ctx->gpr[5], lines = (uint32_t)ctx->gpr[6];
    const uint32_t mark = (uint32_t)ctx->gpr[7];
    const int32_t most = (int32_t)ctx->gpr[8];
    if (!M::r16(str)) return;
    const auto rf = [](uint32_t a) { return d3_rf<M>(a); };
    text::Sizing z = { rf(at), rf(at + 4), rf(at + 8), rf(at + 12), rf(at + 16), rf(at + 20), M::r32(at + 24), rf(at + 28), rf(at + 32), rf(at + 36) };
    text::Lines l = { M::r32(lines), M::r32(lines + 4), M::r32(lines + 8) };
    const text::Lines was = l;
    const float y = z.y;
    text::wrap<M>(ctx, s, z, (float)ctx->fpr[1], str, l, mark, most);
    if (l.num != was.num) {
        M::w32(lines + 4, l.num);
        if (l.max != was.max) M::w32(lines + 8, l.max);
        if (l.data != was.data) M::w32(lines, l.data);
    }
    if (memcmp(&y, &z.y, 4)) d3_wf<M>(at + 4, z.y);
    ctx->gpr[1] = sp;
}

template <class M> void d3_TextDrawString(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t s = (uint32_t)sp, font = (uint32_t)ctx->gpr[8], str = (uint32_t)ctx->gpr[7], c = (uint32_t)ctx->gpr[9];
    const double* fp = ctx->fpr;
    const auto rf = [](uint32_t a) { return d3_rf<M>(a); };
    int32_t n = 0;
    if (font && str) {
        const text::Style st = { (float)fp[1], (float)fp[2], (float)fp[3], (float)fp[4], (float)fp[5], (float)fp[6], (float)fp[7], (float)fp[8],
                                 M::r32(s + 0x84), M::r32(s + 0x8C), M::r32(s + 0x94), M::r32(s + 0xAC), { rf(c), rf(c + 4), rf(c + 8), rf(c + 12) } };
        n = text::draw_string<M>(ctx, s, (uint32_t)ctx->gpr[3], str, font, st);
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = (uint64_t)(int64_t)n;
}

#define BOTH(NAME)                                  \
    template void d3_##NAME<MemDirect>(ppu_context*); \
    template void d3_##NAME<MemOverlay>(ppu_context*);
BOTH(TextWrapped)
BOTH(TextLength)
BOTH(TextLines)
BOTH(TextDrawString)
