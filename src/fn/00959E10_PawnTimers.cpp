// D3FN 00959E10 PawnTimers ret=none unused=r3,f1 depth=4
// A pawn's frame, first part: its four lists of timers, its effects on or off, its gauges, and a few checks that mostly
// find nothing to do. Those are written out here; when there is something to do the game's own function is called.
// r3,f1: scratch of the last virtual's quiet exit (0099A3D0: p/0/1; 0096D080: its timer's float) or of pawn_status.h's switch_effects; not reachable natively (Mac's liveness pass to prove unused)
#include "d3/pawn_status.h"
// D3ALSO 00990924 0098D81C 0095A838 0096D448 0095A348 0096D080 009997A8 0099A3D0 00A63C70 00A63E20 00A63E54 009981E0 00959CAC 009214C4 0093A430 0095B308

namespace {
using namespace d3pawn;

// the virtual at + 0xC98: 00990924, times the frame's length
template <class M> double scaled(ppu_context* ctx, uint32_t p, double v)
{
    const uint32_t d = slot<M>(p, 0xC98);
    if (d == 0x019610E8) return (float)(v * (double)d3_rf<M>(p + 0x51C));
    ctx->gpr[3] = p;
    ctx->fpr[1] = v;
    vcall<M>(ctx, d);
    return ctx->fpr[1];
}

// A virtual without arguments; quiet says, with the function known, that it would do nothing.
template <class M, class Q> void maybe(ppu_context* ctx, uint32_t p, uint32_t s, uint32_t known, Q quiet)
{
    const uint32_t d = slot<M>(p, s);
    if (d == known && quiet()) return;
    ctx->gpr[3] = p;
    vcall<M>(ctx, d);
}

template <class M> void effects(ppu_context* ctx, uint32_t p, uint32_t on)
{
    const uint32_t d = slot<M>(p, 0xC4C);
    if (d == 0x01961050) {
        switch_effects<M>(ctx, p, on, 1);
        return;
    }
    ctx->gpr[3] = p;
    ctx->gpr[4] = on;
    ctx->gpr[5] = 1;
    vcall<M>(ctx, d);
}
}  // namespace

template <class M> void d3_PawnTimers(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    const double frame = d3_rf<M>(0x00959E00);
    d3_wf<M>(p + 0x51C, (float)(ctx->fpr[1] * (double)d3_rf<M>(0x00959DFC)));
    const double dt = scaled<M>(ctx, p, frame);
    d3ctr::tick_virtual<M>(ctx, M::r32(p + 0x5DC), dt);
    if (M::r32(M::r32(p + 0x460) + 0x47C) & 0x40000000) {
        effects<M>(ctx, p, 0);
        ctx->gpr[1] = sp;
        return;
    }
    effects<M>(ctx, p, 1);
    maybe<M>(ctx, p, 0x9E8, 0x01960B88, [&] { return !(M::r32(p + 0x15E0) & 0x80000000); });        // 0096D448
    {
        const uint32_t d = slot<M>(p, 0x8C8);
        if (d == 0x01960948) gauges_tick<M>(ctx, p);                                                  // 0095A838
        else {
            ctx->gpr[3] = p;
            vcall<M>(ctx, d);
        }
    }
    maybe<M>(ctx, p, 0x8B4, 0x01960920, [&] { return !(M::r32(p + 0x1130) & 0x80000000); });        // 0095A348
    d3ctr::tick_virtual<M>(ctx, M::r32(p + 0x5D4), dt);
    d3ctr::tick_virtual<M>(ctx, M::r32(p + 0x5D8), dt - frame >= 0.0 ? dt : frame);
    const uint32_t c = M::r32(p + 0x5D4), d = slot<M>(c, 0x12C);
    double left;
    if (d == 0x01963BE0) left = d3_rf<M>(M::r32(c + 0x3C));                                           // 00A63E54
    else {
        ctx->gpr[3] = c;
        ctx->gpr[4] = 0;
        vcall<M>(ctx, d);
        left = ctx->fpr[1];
    }
    if (!(left >= d3_rf<M>(0x00959E04))) {
        const uint32_t other = M::r32(p + 0x5D0);
        d3ctr::tick_virtual<M>(ctx, other, scaled<M>(ctx, p, frame));
    }
    if (!(d3_rf<M>(p + 0x10EC) <= d3_rf<M>(0x00959E08))) {
        const double s = scaled<M>(ctx, p, frame);
        const float v = (float)((double)d3_rf<M>(p + 0x10EC) - s);
        d3_wf<M>(p + 0x10EC, v);
        if (!(v > frame)) M::w32(p + 0x10EC, 0x3F800000);
    }
    maybe<M>(ctx, p, 0x9E4, 0x01960B80, [&] {                                                         // 0096D080
        const uint32_t t = M::r32(p + 0x5D4);
        if (slot<M>(t, 0x128) != 0x01963BD8) return false;
        if (!(d3_rf<M>(M::r32(t + 0x3C) + 28 * 4) < d3_rf<M>(kZeroF))) return true;
        const uint32_t ctl = M::r32(p + 0x460);
        return slot<M>(ctl, 0x3BC) == 0x0195FC00 && (int32_t)M::r32(ctl + 0x4D8) <= 0;                // 009214C4
    });
    maybe<M>(ctx, p, 0xDAC, 0x01961310, [&] { return !M::r8(p + 0x2BC8) && !M::r32(p + 0x2C40); });  // 009997A8
    maybe<M>(ctx, p, 0xDB0, 0x01961318, [&] {                                                         // 0099A3D0
        const uint32_t extra = M::r32(p + 0x2CB8);
        return !extra || !(M::r32(extra + 0x78) & 0x20000) || !M::r32(M::r32(p + 0x460) + 0x414);
    });
    ctx->gpr[1] = sp;
}
template void d3_PawnTimers<MemDirect>(ppu_context*);
template void d3_PawnTimers<MemOverlay>(ppu_context*);
