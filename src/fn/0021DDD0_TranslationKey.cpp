// D3FN 0021DDD0 TranslationKey ret=none unused=r3,f1,v2 depth=2
// A bone's translation at a time, from a compressed track: its two keys, blended. The scale beside it is kept.
// Formats: 1 floats (the stored ones), 2 halfwords, 3 packed 11 11 10 with ranges, 6 none.
#include "d3/anim_keys.h"
D3_LIFTED_DECL(0021DDD0);

template <class M> void d3_TranslationKey(ppu_context* ctx)
{
    if (!d3_translation_key<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[8], (float)ctx->fpr[2]))
        D3_LIFTED(M, ctx, 0021DDD0);        // an unknown format: the original's error message
}
template void d3_TranslationKey<MemDirect>(ppu_context*);
template void d3_TranslationKey<MemOverlay>(ppu_context*);
