// D3FN 011474A4 NextActor ret=none unused=r3 depth=1 state=wip
// FActorIterator::operator++(this): the next actor of the world's levels, skipping empty places and levels that are
// hidden. Fetches what the update of the actors after it will need.
#include "d3/actor_components.h"

template <class M> void d3_NextActor(ppu_context* ctx)
{
    const uint32_t it = (uint32_t)ctx->gpr[3];          // actor index, level index, at the end, how many, the actor
    uint32_t li = M::r32(it + 4);
    uint32_t lvl = M::r32(M::r32(M::r32(kGWorld) + 0x44) + li * 4);
    uint32_t idx = M::r32(it);
    uint32_t actor = 0;
    int32_t n = (int32_t)M::r32(lvl + 0x2AC);
    if (M::r32(it + 8) == 0) {
        uint32_t count = 0;
        bool counted = false;
        for (;;) {
            bool found = false;
            if (!(M::r32(lvl + 0x388) && M::r32(0x019BD6EC) == 0)) {
                idx++;
                found = (int32_t)idx < n;
            }
            if (!found) {
                const uint32_t world = M::r32(kGWorld);
                li++;
                M::w32(it + 4, li);
                if ((int32_t)li >= (int32_t)M::r32(world + 0x48)) {
                    idx = 0;
                    M::w32(it + 4, 0);
                    M::w32(it + 8, 1);
                    break;
                }
                lvl = M::r32(M::r32(world + 0x44) + li * 4);
                n = (int32_t)M::r32(lvl + 0x2AC);
                if (M::r32(lvl + 0x388) && M::r32(0x019BD6EC) == 0) continue;
                idx = 0;
                if (n <= 0) continue;
            }
            if (!counted) {
                counted = true;
                count = M::r32(it + 0xC);
            }
            count++;
            const uint32_t list = M::r32(lvl + 0x2A8);
            actor = M::r32(list + idx * 4);
            if (actor) {
                d3ac::fetch_ahead<M>(list, (int32_t)idx, n);
                break;
            }
        }
        if (counted) M::w32(it + 0xC, count);
    }
    M::w32(it + 0x10, actor);
    M::w32(it, idx);
}
template void d3_NextActor<MemDirect>(ppu_context*);
template void d3_NextActor<MemOverlay>(ppu_context*);
