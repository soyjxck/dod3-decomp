// D3FN 007717A8 AttachedObjects ret=none unused=r3 depth=3 state=wip
// The objects attached to one (r4) that cast a shadow of the kind r5 asks for, added to the array at r6: a look in the
// scene's map, and again for each object found.
#include "d3/shadow_object.h"

template <class M> void d3_AttachedObjects(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t renderer = (uint32_t)ctx->gpr[3], info = (uint32_t)ctx->gpr[4], array = (uint32_t)ctx->gpr[6];
    const bool first_kind = (uint32_t)ctx->gpr[5] != 0;
    ctx->gpr[1] = sp - 0xE0;
    shadows::attached<M>(ctx, M::r32(renderer), info, first_kind, array);
    ctx->gpr[1] = sp;
}
template void d3_AttachedObjects<MemDirect>(ppu_context*);
template void d3_AttachedObjects<MemOverlay>(ppu_context*);
