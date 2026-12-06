// D3FN 009857D8 HitMark ret=none unused=r3,f1 depth=3
// Does the screen show a mark at this pawn (its attack's warning)? Nearly always not: then only a flag is cleared and the
// screen told. All that decides it is only read here; when there may be a mark, the original is called instead.
#include "d3/pawn_speed.h"
// D3ALSO 00A63E54 00959A14 009362E8 00949E18 009DE8BC
D3_LIFTED_DECL(009857D8);

namespace {
using namespace d3pawn;

template <class M> __attribute__((noinline)) void original(ppu_context* ctx) { D3_LIFTED(M, ctx, 009857D8); }

// true: certainly no mark (and nothing the original would call changes anything)
template <class M> bool no_mark(ppu_context* ctx, uint32_t p)
{
    if (const uint32_t cfg = M::r32(p + 0x5EC)) {
        const uint32_t f = M::r32(cfg + 0x14C);
        if (f & 0x400000) return false;
        if ((f & 0x200000) && cfg != M::r32(p + 0x5F0)) return false;
    }
    const uint32_t counter = M::r32(p + 0x5D4), vt = M::r32(p);
    if (slot<M>(counter, 0x12C) != 0x01963BE0 || M::r32(vt + 0x888) != 0x019608C8 || M::r32(vt + 0x57C) != 0x019602B0) return false;
    if (!(d3_rf<M>(M::r32(counter + 0x3C) + 33 * 4) <= d3_rf<M>(0x00193150))) return false;
    if (M::r32(p + 0x520) & 0x10000) return false;
    const uint32_t table = M::r32(M::r32(M::r32(p + 0x460) + 0x3A8) + 0xF8), w = table + weight_class<M>(ctx, p) * 104;
    if (w && M::r8(w + 0x66)) return false;
    const uint32_t boss = M::r32(0x019A72D8);               // ASqex03GamePawnNpc_Bs09_0_Galgaliel's class
    if (!boss || is_a<M>(p, boss)) return false;
    return M::r8(p + 0x453) != 143 || M::r32(vt + 0x748) == 0x01960648;
}
}  // namespace

template <class M> void d3_HitMark(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3];
    const uint64_t r3 = ctx->gpr[3];
    if (!no_mark<M>(ctx, p)) {
        ctx->gpr[3] = r3;
        return original<M>(ctx);
    }
    const uint32_t ctl = M::r32(p + 0x460);
    uint32_t hud = M::r32(ctl + 0x410);
    if (hud) hud = M::r32(hud + 0x3AC);
    const uint32_t hud_class = hud ? M::r32(0x019A73E4) : 1;
    if (!hud_class) return original<M>(ctx);
    M::w32(p + 0x520, M::r32(p + 0x520) & ~0x20000u);
    if (!hud) return;
    if (!is_a<M>(hud, hud_class)) hud = 0;
    const uint32_t d = slot<M>(hud, 0x3A8), code = M::r32(d);
    if (code == 0x009DE8BC && (M::r32(M::r32(M::r32(hud + 0x730) + 0x420) + 0x3C) != 2 || !M::r32(hud + 0x548))) return;
    ctx->gpr[1] -= 0xF0;
    ctx->gpr[3] = hud;
    ctx->gpr[4] = p;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] += 0xF0;
}
template void d3_HitMark<MemDirect>(ppu_context*);
template void d3_HitMark<MemOverlay>(ppu_context*);
