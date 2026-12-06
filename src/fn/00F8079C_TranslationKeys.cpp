// D3FN 00F8079C TranslationKeys ret=none depth=3
// The translations of all bones of a sequence at a time (00F8079C).
#include "d3/anim_keys.h"

template <class M> void d3_TranslationKeys(ppu_context* ctx)
{
    const uint32_t atoms_at = (uint32_t)ctx->gpr[4], pairs = (uint32_t)ctx->gpr[5], seq = (uint32_t)ctx->gpr[6];
    const uint32_t looping = (uint32_t)ctx->gpr[8];
    const int32_t count = (int32_t)M::r32(pairs + 0x800);
    if (count <= 0) return;
    const float time = (float)ctx->fpr[1];
    float rel = time / d3_rf<M>(seq + 0x68);
    if (rel != rel) rel = __builtin_nanf("");       // 0 / 0 of a sequence with no length: the sign is kept in a global
    const uint32_t atoms = M::r32(atoms_at), offsets = M::r32(seq + 0xB8);
    d3_fetch_headers<M>(pairs, (uint32_t)count, seq, 0);
    for (uint32_t i = 0; i < (uint32_t)count; i++) {
        d3_fetch_keys<M>(pairs, i + 4, (uint32_t)count, seq, 0, rel);
        const uint32_t atom = atoms + (M::r32(pairs + i * 8) << 5);
        const uint32_t offset = M::r32(offsets + M::r32(pairs + i * 8 + 4) * 8 + 0);
        if (!d3_translation_key<M>(atom, seq, offset, looping, rel)) {      // an unknown format
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0xC0;
            ctx->gpr[3] = atom;
            ctx->gpr[4] = seq;
            ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)offset;
            ctx->gpr[6] = offsets + M::r32(pairs + i * 8 + 4) * 8;
            ctx->gpr[8] = looping;
            ctx->fpr[1] = time;
            ctx->fpr[2] = rel;
            D3_CALL(M, ctx, 0021DDD0);
            ctx->gpr[1] = sp;
        }
    }
}
template void d3_TranslationKeys<MemDirect>(ppu_context*);
template void d3_TranslationKeys<MemOverlay>(ppu_context*);
