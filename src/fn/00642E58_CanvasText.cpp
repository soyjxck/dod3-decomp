// D3FN 00642E58 execDrawText ret=r3 unused=f1 depth=2
// D3FN 006425A0 execStrLen ret=r3 unused=f1,v2 depth=2
// D3ALSO 000C4800 003FA928 003FA948 003FC704 003FC7D4
// UCanvas.DrawText and UCanvas.StrLen: the script's arguments worked out by the interpreter of script_vm.h, the text
// itself by text.h. Both leave r3 as the original does: the free's (00010230) when the string has a block, else 0.
// f1 stays unused= in both: without a font it is what the steps of script_vm.h and the log (0002F0D4) leave, and
// StrLen's is otherwise TextLength's (006424A4) last scratch inside text.h.
// v2 stays unused= (StrLen): without a font it is what the script interpreter's calls leave, not reproducible here.
// The functions the headers call, for try.py: D3_CALL(M, ctx, 0001028C) D3_CALL(M, ctx, 00010230) D3_CALL(M, ctx, 000107DC)
//   D3_CALL(M, ctx, 00019594) D3_CALL(M, ctx, 005F8DE4) D3_CALL(M, ctx, 01210F34) D3_CALL(M, ctx, 008AF27C)
//   D3_CALL(M, ctx, 000C8ED4) D3_CALL(M, ctx, 000D3114) D3_CALL(M, ctx, 000D2D1C) D3_CALL(M, ctx, 000179BC)
//   D3_CALL(M, ctx, 0002F0D4) D3_CALL(M, ctx, 00012538) D3_CALL(M, ctx, 008EBD40) D3_CALL(M, ctx, 00E9A588)
//   D3_CALL(M, ctx, 00E99F54) D3_CALL(M, ctx, 00011C30) D3_CALL(M, ctx, 000CF9F0)
#include "d3/script_vm.h"
#include "d3/text.h"

namespace {
using namespace d3vm;

// The next argument of a native function, to `out`.
template <class M> inline void argument(ppu_context* ctx, uint32_t f, uint32_t fr, uint32_t out)
{
    ToMem to{ out };
    M::w32(fr + fCode, step<M>(ctx, f, M::r32(fr + fObject), fr, M::r32(fr + fCode), to));
}
template <class M> inline void given() { M::w32(kRuntimeFlags, M::r32(kRuntimeFlags) & ~2u); }
// An argument to be changed: where it is, or the buffer.
template <class M> inline uint32_t argument_place(ppu_context* ctx, uint32_t f, uint32_t fr, uint32_t buffer)
{
    M::w32(kGPropAddr, 0);
    argument<M>(ctx, f, fr, buffer);
    if (const uint32_t o = M::r32(kGPropObject)) {
        ctx->gpr[3] = o;
        ctx->gpr[4] = M::r32(kGProperty);
        call_code<M>(ctx, f, slot_code<M>(o, vNotify));
    }
    const uint32_t at = M::r32(kGPropAddr);
    return at ? at : buffer;
}
template <class M> inline void free_text(ppu_context* ctx, uint32_t f, uint32_t s)
{
    const uint32_t p = M::r32(s);
    if (!p) return;
    M::w32(s + 4, 0);
    M::w32(s + 8, 0);
    text::free_<M>(ctx, f, p);
}
// The screen's scale for text, when there is one.
template <class M> inline bool scaled(uint32_t limit)
{
    return !M::r32(0x01A130E4) && !(d3_rf<M>(0x01A130E0) >= d3_rf<M>(limit));
}
}  // namespace

template <class M> void d3_execDrawText(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t f = (uint32_t)sp - 0x180, obj = (uint32_t)ctx->gpr[3], fr = (uint32_t)ctx->gpr[4], str = f + 0xC4;
    for (uint32_t i = 0; i < 3; i++) M::w32(str + 4 * i, 0);
    argument<M>(ctx, f, fr, str);
    M::w32(f + 0xB0, 1);
    given<M>();
    argument<M>(ctx, f, fr, f + 0xB0);                     // a new line afterwards?
    const bool line = M::r32(f + 0xB0) != 0;
    M::w32(f + 0xB4, 0x3F800000);
    given<M>();
    argument<M>(ctx, f, fr, f + 0xB4);
    M::w32(f + 0xB8, 0x3F800000);
    given<M>();
    argument<M>(ctx, f, fr, f + 0xB8);
    given<M>();
    const uint32_t info = argument_place<M>(ctx, f, fr, f + 0xE0);
    if (M::r32(kRuntimeFlags) & 2)
        for (uint32_t i = 0; i < 10; i++) M::w32(info + 4 * i, 0);
    M::w32(fr + fCode, M::r32(fr + fCode) + 1);
    const uint32_t font = M::r32(obj + 0x3C);
    if (!font) {
        ctx->gpr[1] = f;
        ctx->gpr[3] = fr;
        ctx->gpr[4] = 767;
        ctx->gpr[5] = 0x015E33D4;                          // "DrawText: No font"
        D3_CALL(M, ctx, 0002F0D4);
        free_text<M>(ctx, f, str);
        if (!M::r32(str)) ctx->gpr[3] = 0;
        ctx->gpr[1] = sp;
        return;
    }
    M::w32(f + 0xBC, 0);
    M::w32(f + 0xC0, 0);
    const float x = d3_rf<M>(obj + 0x50), y = d3_rf<M>(obj + 0x54);
    float sx = d3_rf<M>(f + 0xB4), sy = d3_rf<M>(f + 0xB8);
    if (scaled<M>(0x00642E48)) {
        const float k = d3_rf<M>(0x00642E4C);
        sx = d3_rf<M>(0x01A130E0) * k * sx;
        sy = d3_rf<M>(0x01A130E0) * k * sy;
    }
    const uint32_t text_at = M::r32(str + 4) ? M::r32(str) : text::kEmptyText;
    if (M::r32(info) >> 31) {                              // in one line
        const float px = d3_rf<M>(obj + 0x40) + x, py = d3_rf<M>(obj + 0x44) + y, gap = d3_rf<M>(0x00642E50);
        // cut to whole numbers of 64 bits
        const auto cut = [](float v) -> float {
            if (v != v || v < -9223372036854775808.0f) return -9223372036854775808.0f;
            return v >= 9223372036854775808.0f ? (float)INT64_MAX : (float)(int64_t)v;
        };
        const text::Style s = { cut(px), cut(py), d3_rf<M>(obj + 0x58), sx, sy, gap, gap, d3_rf<M>(0x00642E44), 0, 2, 1, info,
                                text::linear<M>(obj + 0x60) };
        text::draw_string<M>(ctx, f, M::r32(obj + 0x70), text_at, font, s);
    } else {
        text::wrapped<M>(ctx, f, obj, 1, f + 0xBC, f + 0xC0, font, sx, sy, text_at, info);
    }
    float nx = x;
    if (line) d3_wf<M>(obj + 0x54, y + (float)(int32_t)M::r32(f + 0xC0));
    else nx = d3_rf<M>(obj + 0x50) + (float)(int32_t)M::r32(f + 0xBC);
    d3_wf<M>(obj + 0x50, nx);
    free_text<M>(ctx, f, str);
    if (!M::r32(str)) ctx->gpr[3] = 0;
    ctx->gpr[1] = sp;
}

template <class M> void d3_execStrLen(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t f = (uint32_t)sp - 0xE0, obj = (uint32_t)ctx->gpr[3], fr = (uint32_t)ctx->gpr[4], str = f + 0x80;
    for (uint32_t i = 0; i < 3; i++) M::w32(str + 4 * i, 0);
    argument<M>(ctx, f, fr, str);
    M::w32(f + 0x70, 0);
    const uint32_t wide = argument_place<M>(ctx, f, fr, f + 0x70);
    M::w32(f + 0x74, 0);
    const uint32_t high = argument_place<M>(ctx, f, fr, f + 0x74);
    M::w32(fr + fCode, M::r32(fr + fCode) + 1);
    const uint32_t font = M::r32(obj + 0x3C);
    if (!font) {
        ctx->gpr[1] = f;
        ctx->gpr[3] = fr;
        ctx->gpr[4] = 769;
        ctx->gpr[5] = 0x015E339C;                          // "No Font"
        D3_CALL(M, ctx, 0002F0D4);
    } else {
        M::w32(f + 0x78, 0);
        M::w32(f + 0x7C, 0);
        const uint32_t x = M::r32(obj + 0x50), y = M::r32(obj + 0x54), left = M::r32(obj + 0x40), top = M::r32(obj + 0x44);
        M::w32(obj + 0x50, 0);
        M::w32(obj + 0x54, 0);
        M::w32(obj + 0x40, 0);
        M::w32(obj + 0x44, 0);
        float scale = d3_rf<M>(0x00642590);
        if (scaled<M>(0x00642594)) scale = d3_rf<M>(0x01A130E0) * d3_rf<M>(0x00642598);
        text::measure<M>(ctx, f, obj, font, scale, scale, f + 0x78, f + 0x7C, 0x0159C300, M::r32(str + 4) ? M::r32(str) : text::kEmptyText);
        M::w32(obj + 0x54, y);
        M::w32(obj + 0x50, x);
        M::w32(obj + 0x44, top);
        M::w32(obj + 0x40, left);
        d3_wf<M>(wide & ~3u, (float)(int32_t)M::r32(f + 0x78));
        d3_wf<M>(high & ~3u, (float)(int32_t)M::r32(f + 0x7C));
    }
    free_text<M>(ctx, f, str);
    if (!M::r32(str)) ctx->gpr[3] = 0;
    ctx->gpr[1] = sp;
}

#define BOTH(NAME)                                    \
    template void d3_##NAME<MemDirect>(ppu_context*); \
    template void d3_##NAME<MemOverlay>(ppu_context*);
BOTH(execDrawText)
BOTH(execStrLen)
