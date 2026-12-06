// D3FN 0098C618 PawnEffects ret=none unused=r3,f1 depth=4
// A pawn's frame, the effects' part. First: which of a few effects should be on (the original starts or stops them; a
// frame that has to is the original's, called before anything is written). Then the 65 effects' timers, the shadow's
// strength (0099BCA8 with 009965D0), and the virtuals for the rest.
#include "d3/pawn_fx.h"
// D3ALSO 0098D7C0 00987BA8 0098905C 00989604 00A63E20 0099BCA8 009965D0 0020A788 0098E580 00018EF0 009269A4 000C8ED4
D3_LIFTED_DECL(0098C618);

namespace {
using namespace d3pawn;

template <class M> __attribute__((noinline)) void original(ppu_context* ctx) { D3_LIFTED(M, ctx, 0098C618); }

// 0098D7C0: is effect i there?
template <class M> inline bool there(uint32_t p, uint32_t i) { return M::r32(p + 0x2288 + i * 20) >> 31; }

// 00A63E20 on the counter at + 0x5D0
template <class M> inline bool timer(uint32_t p, uint32_t i) { return !(d3_rf<M>(M::r32(M::r32(p + 0x5D0) + 0x3C) + i * 4) < d3_rf<M>(kZeroF)); }

// The first part. False: something is to start or stop, or a virtual is not the one known here.
template <class M> bool first_part_quiet(uint32_t p, bool* clear)
{
    const uint32_t vt = M::r32(p);
    if (M::r32(vt + 0xC44) != 0x01961040 || M::r32(vt + 0xB50) != 0x01960E58) return false;
    if (!(d3_rf<M>(p + 0x1058) < d3_rf<M>(0x0098C608)) && M::r8(p + 0x102D) != 1) return false;      // asks the manager too
    if (there<M>(p, 23) || there<M>(p, 22) || there<M>(p, 21)) return false;
    if (M::r32(vt + 0xB8C) != 0x01960ED0) return false;
    if (M::r32(M::r32(M::r32(p + 0x5D0)) + 0x128) != 0x01963BD8) return false;
    bool want = timer<M>(p, 8);
    if (!want) {
        if (M::r32(vt + 0xBB4) != 0x01960F20) return false;
        want = timer<M>(p, 9) && M::r8(p + 0x1032) != 2;
    }
    if (there<M>(p, 27) != want) return false;
    *clear = (M::r32(p + 0x524) & 0x80000) != 0;
    const uint32_t cfg = M::r32(p + 0x5EC);
    if (cfg && (M::r32(cfg + 0x14C) & 0x40000)) {
        const uint32_t f = M::r32(cfg + 0x148);
        bool over = false;
        if (!(f & 0x100000) && !(d3_rf<M>(p + 0x494) < d3_rf<M>(cfg + 0x1BC))) over = true;
        if (!(f & 0x80000) && !(d3_rf<M>(p + 0x498) < d3_rf<M>(cfg + 0x1BC))) over = true;
        if (!(f & 0x40000) && !(d3_rf<M>(p + 0x49C) < d3_rf<M>(cfg + 0x1BC))) over = true;
        if (!(f & 0x20000) && d3_rf<M>(p + 0x4A0) >= d3_rf<M>(cfg + 0x1BC)) over = true;
        return over ? there<M>(p, 61) : there<M>(p, 60);
    }
    return !there<M>(p, 60) && !there<M>(p, 61);
}

// 0098E580: would it do nothing?
template <class M> bool loops_quiet(uint32_t p)
{
    for (uint32_t i = 32; i <= 49; i++) {
        const uint32_t e = p + 0x2288 + i * 20;
        if (!(M::r32(e) >> 31)) continue;
        const uint32_t c = M::r32(e + 4);
        if (c && !(M::r32(c + 0x224) & 0x1000000)) return false;
    }
    if (M::r32(p + 0xAC) & 0x20000000) return true;
    const uint32_t mesh = M::r32(p + 0x384);
    if (mesh && !(M::r32(mesh + 0x3BC) & 0x80000)) return true;
    if (M::r32(p + 0x528) & 0x4000) return true;
    const uint32_t fx = M::r32(p + 0x2CC0);
    if (fx && (int32_t)M::r32(fx + 0x60) > 0) return false;
    const uint32_t cfg = M::r32(p + 0x5EC);
    if (cfg && (int32_t)M::r32(cfg + 0x24C) > 0) return false;
    return (int32_t)M::r32(p + 0x27A4) <= 0;
}

template <class M> inline void virt(ppu_context* ctx, uint32_t p, uint32_t s)
{
    ctx->gpr[3] = p;
    vcall<M>(ctx, slot<M>(p, s));
}
}  // namespace

template <class M> void d3_PawnEffects(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    bool clear;
    if (!first_part_quiet<M>(p, &clear)) return original<M>(ctx);
    if (clear) M::w32(p + 0x524, M::r32(p + 0x524) & ~0x80000u);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x140;
    const float low = d3_rf<M>(0x0098C60C), off = d3_rf<M>(0x0098C610);
    float dt = d3_rf<M>(p + 0x51C);
    for (uint32_t i = 0; i < 65; i++) {
        const uint32_t at = p + 0x2298 + i * 20;
        const float t = d3_rf<M>(at);
        if (!(t < low)) d3_wf<M>(at, t - dt);
        else if (!(t == off)) {                             // it ran out: the script's event
            M::w32(at, 0xC37F0000);
            const uint32_t par = (uint32_t)ctx->gpr[1] + 0x70;
            M::w32(par, i);
            ctx->gpr[3] = p;
            ctx->gpr[4] = (uint64_t)M::r32(0x01A835C0) << 32 | M::r32(0x01A835C4);
            ctx->gpr[5] = 0;
            D3_CALL(M, ctx, 000C8ED4);
            ctx->gpr[4] = ctx->gpr[3];
            ctx->gpr[5] = par;
            ctx->gpr[6] = 0;
            virt<M>(ctx, p, 0x100);
            dt = d3_rf<M>(p + 0x51C);
        }
    }
    if (player_mode(M::r8(p + 0x5E0))) virt<M>(ctx, p, 0xC7C);
    else if (slot<M>(p, 0xDE0) == 0x01961378) shadow_value<M>(ctx, p);
    else virt<M>(ctx, p, 0xDE0);
    virt<M>(ctx, p, 0xC70);
    if (!(slot<M>(p, 0xC5C) == 0x01961070 && loops_quiet<M>(p))) virt<M>(ctx, p, 0xC5C);
    virt<M>(ctx, p, 0xC64);
    const uint32_t fx = M::r32(p + 0x2CC0), k = M::r32(p + 0x112C);
    if ((int32_t)M::r32(fx + 0x70) > (int32_t)k && (M::r32(M::r32(fx + 0x6C) + k * 48) & 0x80000000)) virt<M>(ctx, p, 0xC6C);
    const uint32_t b50 = slot<M>(p, 0xB50);
    bool second;
    if (b50 == 0x01960E58) second = M::r8(p + 0x102D) == 1;
    else {
        ctx->gpr[3] = p;
        ctx->gpr[4] = 1;
        vcall<M>(ctx, b50);
        second = (uint32_t)ctx->gpr[3] != 0;
    }
    if (second) virt<M>(ctx, p, 0x9D0);
    const uint32_t last = slot<M>(p, 0xC1C);
    if (last != 0x01960FF0) {                               // 00018EF0: nothing
        ctx->gpr[3] = p;
        vcall<M>(ctx, last);
    }
    ctx->gpr[1] = sp;
}
template void d3_PawnEffects<MemDirect>(ppu_context*);
template void d3_PawnEffects<MemOverlay>(ppu_context*);
