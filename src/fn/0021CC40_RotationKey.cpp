// D3FN 0021CC40 RotationKey ret=none unused=r3,f1,v2 depth=2
// A bone's rotation at a time, from a compressed track: its two keys, blended the short way round and made a unit
// quaternion. Formats: 1 three floats, 2 three halfwords, 3 and 4 packed 11 11 10 (3 with ranges), 5 packed floats, 6 none.
#include "d3/anim_keys.h"
D3_LIFTED_DECL(0021CC40);

template <class M> void d3_RotationKey(ppu_context* ctx)
{
    if (!d3_rotation_key<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[8], (float)ctx->fpr[2]))
        D3_LIFTED(M, ctx, 0021CC40);        // an unknown format: the original's error message
}
template void d3_RotationKey<MemDirect>(ppu_context*);
template void d3_RotationKey<MemOverlay>(ppu_context*);
