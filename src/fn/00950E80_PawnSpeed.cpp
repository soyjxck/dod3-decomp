// D3FN 00950E80 PawnSpeed ret=r3,f1 depth=3
// How fast a pawn's animation plays this frame: a product of some fifteen factors, given to the animation (+ 0x122C keeps
// it). The virtuals it asks for the factors are written out.
#include "d3/pawn_speed.h"
// D3ALSO 009362E8 00A63E54 00949E18 00959A14 00959568 00937870 00937B84 00018EF0 00952B2C 00988490 0092230C 00950D14

namespace {
using namespace d3pawn;
using d3v::fma1;

inline float mul(double a, double b) { return (float)(a * b); }

template <class M> uint32_t ask(ppu_context* ctx, uint32_t p, uint32_t d)
{
    ctx->gpr[3] = p;
    vcall<M>(ctx, d);
    return (uint32_t)ctx->gpr[3];
}
}  // namespace

template <class M> void d3_PawnSpeed(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    uint32_t cfg = M::r32(p + 0x5EC);
    if (!cfg) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xF0;
    if (M::r32(cfg + 0xC0) & 0x40000000) {                  // a loop of the animation has ended
        const double now = anim_place<M>(ctx, p);
        const uint32_t loops = M::r32(p + 0x654);
        if (!((double)d3_rf<M>(p + 0x658) <= now)) {
            if (!(M::r32(M::r32(p + 0x5EC) + 0x13C) & 0x10000000)) M::w32(p + 0x2010, 0xFFFFFFFF);
            M::w32(p + 0x654, loops + 1);
        }
    }
    d3_wf<M>(p + 0x658, (float)anim_place<M>(ctx, p));

    const uint32_t kind = kind_entry<M>(p);
    float base = d3_rf<M>(kind + 0xC);
    const float one = d3_rf<M>(0x00950E60);
    const uint32_t counter = M::r32(p + 0x5D4), d12c = slot<M>(counter, 0x12C);
    double left;
    if (d12c == 0x01963BE0) left = d3_rf<M>(M::r32(counter + 0x3C));                                  // 00A63E54
    else {
        ctx->gpr[4] = 0;
        ask<M>(ctx, counter, d12c);
        left = ctx->fpr[1];
    }
    const float slowed = (double)d3_rf<M>(0x00950E64) - left >= 0.0 ? one : d3_rf<M>(0x00950E68);
    const float of = d3_rf<M>(p + 0x1228), part = d3_rf<M>(p + 0x1224);
    const uint64_t tiny_bits = M::r64(0x00950E70);
    double tiny;
    memcpy(&tiny, &tiny_bits, 8);
    if (!((double)of <= tiny)) {
        const float t = part / of, from = d3_rf<M>(kind + 0xC);
        base = fma1(d3_rf<M>(kind + 0x10) - from, t, from);
    }
    const float more = d3_rf<M>(p + 0xFE4), zero = d3_rf<M>(0x00950E6C);
    const float extra = (double)d3_rf<M>(0x00950E78) - (double)more >= 0.0 ? zero : more;
    float chase = one;
    if ((M::r32(M::r32(p + 0x5EC) + 0x140) & 0x80000) && M::r8(p + 0x840) == 2) {
        ctx->gpr[3] = p;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 00950D14);
        const uint32_t e = (uint32_t)ctx->gpr[3];
        const float from = d3_rf<M>(e + 8);
        chase = fma1(d3_rf<M>(e + 0xC) - from, d3_rf<M>(p + 0x13D0), from);
    }
    const uint32_t d748 = slot<M>(p, 0x748);
    const bool held = d748 == 0x01960648 ? M::r8(p + 0x10DC) != 0 : ask<M>(ctx, p, d748) != 0;        // 00949E18
    const float stop = held && (M::r32(M::r32(p + 0x5EC) + 0x144) & 0x4000) ? zero : one;
    const float frozen = M::r32(p + 0x1330) & 0x40000000 ? zero : one;

    const uint32_t d888 = slot<M>(p, 0x888), table = M::r32(M::r32(p + 0x460) + 0x3A8);
    const uint32_t cls = d888 == 0x019608C8 ? weight_class<M>(ctx, p) : ask<M>(ctx, p, d888);
    const uint32_t d854 = slot<M>(p, 0x854);
    const float weight = d3_rf<M>(M::r32(table + 0xF8) + cls * 104);
    double f854;
    if (d854 == 0x01960860 && !player_mode(M::r8(p + 0x5E0))) f854 = d3_rf<M>(0x0008C3F0);            // 00959568
    else {
        ask<M>(ctx, p, d854);
        f854 = ctx->fpr[1];
    }
    cfg = M::r32(p + 0x5EC);
    const float fe0 = d3_rf<M>(p + 0xFE0), aa4 = d3_rf<M>(p + 0x2AA4);
    float ab0 = one, gone = one;
    const uint32_t flags = M::r32(p + 0x2ADC);
    const int32_t move = (int32_t)M::r32(cfg + 0x114);
    const uint32_t d5b4 = slot<M>(p, 0x5B4);
    if (move >= 8 && move <= 13) {
        const float v = d3_rf<M>(p + 0x2AB0);
        ab0 = (double)zero - (double)v >= 0.0 ? one : v;
    }
    if ((flags & 0x800) && move >= 1 && move <= 7) gone = zero;
    double f5b4;
    if (d5b4 == 0x01960320 && (M::r8(p + 0x453) != 0 || move != 119)) f5b4 = d3_rf<M>(0x00937868);    // 00937870
    else {
        ask<M>(ctx, p, d5b4);
        f5b4 = ctx->fpr[1];
    }
    float v = (extra + base) * d3_rf<M>(p + 0x108C);
    const float f5fc = d3_rf<M>(p + 0x5FC);
    v = v * slowed;
    v = v * chase;
    v = v * f5fc;
    v = v * stop;
    v = v * frozen;
    v = v * weight;
    v = mul(v, f854);
    v = v * fe0;
    v = v * aa4;
    v = v * ab0;
    v = v * gone;
    v = mul(v, f5b4);
    const uint32_t d5d0 = slot<M>(p, 0x5D0);
    if (d5d0 == 0x01960358) {                               // 00937B84
        ctx->gpr[1] = sp - 0xF0 - 0x70;
        const uint32_t s = M::r32(p + 0x604 + M::r32(p + 0x60C) * 4);
        ctx->gpr[3] = s;
        ctx->fpr[1] = v;
        vcall<M>(ctx, slot<M>(s, 0x1F0));
        ctx->gpr[1] = sp - 0xF0;
    } else {
        ctx->fpr[1] = v;
        ask<M>(ctx, p, d5d0);
    }
    d3_wf<M>(p + 0x122C, v);

    // the kind of motion's own function (a C++ pointer to member)
    cfg = M::r32(p + 0x5EC);
    uint32_t k = 0;
    if (cfg) {
        k = M::r8(cfg + 0x124);
        if (k >= 15) k = 0;
    }
    uint32_t fn = M::r32(0x01611ACC + k * 8);
    const uint32_t self = p + M::r32(0x01611ACC + k * 8 + 4);
    if (fn & 1) fn = M::r32(M::r32(self) + fn - 1);
    const uint32_t code = M::r32(fn);
    if (code != 0x00018EF0) {                               // which does nothing
        ctx->gpr[3] = self;
        d3_icall<M>(ctx, code);
    }
    const uint32_t d790 = slot<M>(p, 0x790);
    bool quiet = false;
    if (d790 == 0x019606D8) {                               // 00952B2C: nothing without a list
        cfg = M::r32(p + 0x5EC);
        quiet = !cfg || (int32_t)M::r32(cfg + 0x158) <= 0;
    }
    if (!quiet) ask<M>(ctx, p, d790);
    ctx->gpr[3] = 0;    // r3 as the original leaves it without the 0xB74 call: the 0x528 bit it tested (0); else 0xB74's r3
    if (M::r32(p + 0x528) & 0x20000) ask<M>(ctx, p, slot<M>(p, 0xB74));
    ctx->gpr[1] = sp;
}
template void d3_PawnSpeed<MemDirect>(ppu_context*);
template void d3_PawnSpeed<MemOverlay>(ppu_context*);
