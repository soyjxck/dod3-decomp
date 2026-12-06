// D3FN 01124BA4 TickActors ret=none unused=r3,f1 depth=1
// D3FN 01125130 TickDeferredActors ret=none unused=r3,f1 depth=1
// D3FN 003A6990 TickComponents ret=none unused=r3,f1 depth=1
// D3FN 011254D0 TickDeferredComponents ret=none unused=r3,f1 depth=1
// The actor loop of a frame's tick groups: every actor of every level in order (01124BA4), or those put off to this tick
// group (01125130), each with its components (003A6990); and the components put off (011254D0). What it calls for every
// actor (Tick, TickAuthoritative, the timers) is in d3/actor_tick.h and is called directly.
#include "d3/actor_tick.h"

using namespace d3act;

template <class M> void d3_TickActors(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1], fr = sp - 0xD0, type_reg = ctx->gpr[5];
    const uint32_t w = (uint32_t)ctx->gpr[3], lists = (uint32_t)ctx->gpr[6], type = (uint32_t)type_reg;
    const double dt = ctx->fpr[1];
    empty_spawned<M>(ctx, fr, w);
    int32_t l = 0, i = -1;
    for (;;) {
        // the next actor: the next place of this level, or the first of the next level that takes part
        const uint32_t world = M::r32(kWorld);
        uint32_t at = M::r32(world + 0x44) + (uint32_t)l * 4;
        uint32_t level = M::r32(at), a = 0;
        int32_t n = (int32_t)M::r32(level + 0x2AC);
        bool end = false;
        do {
            if (M::r32(level + 0x388) == 0 || M::r32(0x019BD6EC) != 0) i++;
            else i = 0x7FFFFFFF;
            if (i >= n) {
                for (;;) {
                    l++;
                    if (l >= (int32_t)M::r32(world + 0x48)) {
                        end = true;
                        break;
                    }
                    at += 4;
                    level = M::r32(at);
                    n = (int32_t)M::r32(level + 0x2AC);
                    i = 0;
                    if ((M::r32(level + 0x388) == 0 || M::r32(0x019BD6EC) != 0) && n > 0) break;
                }
                if (end) break;
            }
            const uint32_t list = M::r32(level + 0x2A8);
            prefetch_list<M>(list, i, n);
            a = M::r32(list + (uint32_t)i * 4);
        } while (!a);
        if (end) break;
        tick_actor<M>(ctx, fr, world, a, dt, type, type_reg, lists);
    }
    tick_spawned<M>(ctx, fr, w, dt, type_reg, lists);
    ctx->gpr[1] = sp;
}

template <class M> void d3_TickDeferredActors(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1], fr = sp - 0xB0, type_reg = ctx->gpr[5];
    const uint32_t w = (uint32_t)ctx->gpr[3], lists = (uint32_t)ctx->gpr[6], type = (uint32_t)type_reg;
    const double dt = ctx->fpr[1];
    empty_spawned<M>(ctx, fr, w);
    for (int32_t i = 0, n; i < (n = (int32_t)M::r32(lists + 4)); i++) {
        const uint32_t list = M::r32(lists);
        prefetch_list<M>(list, i, n);
        tick_actor<M>(ctx, fr, M::r32(kWorld), M::r32(list + (uint32_t)i * 4), dt, type, type_reg, lists);
    }
    tick_spawned<M>(ctx, fr, w, dt, type_reg, lists);
    ctx->gpr[1] = sp;
}

template <class M> void d3_TickComponents(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    tick_components<M>(ctx, sp, (uint32_t)ctx->gpr[3], ctx->fpr[1], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6]);
    ctx->gpr[1] = sp;
}

template <class M> void d3_TickDeferredComponents(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1], fr = sp - 0x90;
    const uint32_t lists = (uint32_t)ctx->gpr[4];
    const double dt = ctx->fpr[1];
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(lists + 0x10); i++) {
        const uint32_t list = M::r32(lists + 0xC);
        uint32_t c = M::r32(list + i * 4);
        if constexpr (!M::overlay)
            if (i + 2 < M::r32(lists + 0x10)) {
                prefetch<M>(M::r32(list + i * 4 + 8));
                prefetch<M>(M::r32(list + i * 4 + 8) + 0x50);
            }
        const uint32_t kill = slot_code<M>(c, 0x30);
        if (kill == kFnObjectPendingKill) {
            if (M::r32(c + 8) & 0x20000000u) continue;
        } else {
            ctx->gpr[3] = c;
            vcall<M>(ctx, fr, kill);
            if ((uint32_t)ctx->gpr[3]) continue;
            c = M::r32(M::r32(lists + 0xC) + i * 4);
        }
        if (!(M::r32(c + 0x50) & 0x80000000u)) continue;            // 002CDCD0
        const uint32_t code = slot_code<M>(c, 0x13C);
        if (code == kFnNothing) continue;
        ctx->gpr[1] = fr - 0x70;
        ctx->gpr[3] = c;
        ctx->fpr[1] = dt;
        call_component_tick<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}

#define BOTH(NAME)                              \
    template void d3_##NAME<MemDirect>(ppu_context*); \
    template void d3_##NAME<MemOverlay>(ppu_context*);
BOTH(TickActors)
BOTH(TickDeferredActors)
BOTH(TickComponents)
BOTH(TickDeferredComponents)
