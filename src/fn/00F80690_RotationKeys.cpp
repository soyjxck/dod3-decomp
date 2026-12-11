// D3FN 00F80690 RotationKeys ret=r3,v2 depth=3
// The rotations of all bones of a sequence at a time (00F80690): every track's, and the quaternion's signs turned over.
#include "d3/anim_keys.h"

template <class M> void d3_RotationKeys(ppu_context* ctx)
{
    const uint32_t atoms_at = (uint32_t)ctx->gpr[4], pairs = (uint32_t)ctx->gpr[5], seq = (uint32_t)ctx->gpr[6];
    const uint32_t looping = (uint32_t)ctx->gpr[8];
    const int32_t count = (int32_t)M::r32(pairs + 0x800);
    if (count <= 0) return;
    const float time = (float)ctx->fpr[1];
    float rel = time / d3_rf<M>(seq + 0x68);
    if (rel != rel) rel = __builtin_nanf("");       // 0 / 0 of a sequence with no length: the sign is kept in a global
    const uint32_t atoms = M::r32(atoms_at), offsets = M::r32(seq + 0xB8);
    d3_fetch_headers<M>(pairs, (uint32_t)count, seq, 4);
    for (uint32_t i = 0; i < (uint32_t)count; i++) {
        d3_fetch_keys<M>(pairs, i + 4, (uint32_t)count, seq, 4, rel);
        const uint32_t atom = atoms + (M::r32(pairs + i * 8) << 5);
        const uint32_t offset = M::r32(offsets + M::r32(pairs + i * 8 + 4) * 8 + 4);
        if (!d3_rotation_key<M>(atom, seq, offset, looping, rel)) {      // an unknown format
            const uint64_t sp = ctx->gpr[1];
            ctx->gpr[1] = sp - 0xC0;
            ctx->gpr[3] = atom;
            ctx->gpr[4] = seq;
            ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)offset;
            ctx->gpr[6] = offsets + M::r32(pairs + i * 8 + 4) * 8;
            ctx->gpr[8] = looping;
            ctx->fpr[1] = time;
            ctx->fpr[2] = rel;
            D3_CALL(M, ctx, 0021CC40);
            ctx->gpr[1] = sp;
        }
        v4_st<M>(atom, v4_fix(v4_ld<M>(atom) * v4_ld<M>(0x01A11EF0)));
        if (i + 1 == (uint32_t)count) M::rd(atom & ~15u, &ctx->vr[2], 16);    // v2: the last rotation, as stored
    }
    // A pointer target, so it hands back what the original leaves: r3 0x01A10000 (the high half of 01A11EF0's address) and
    // v2 the last bone's rotation; with no tracks both are left as they came.
    ctx->gpr[3] = 0x01A10000;
}
template void d3_RotationKeys<MemDirect>(ppu_context*);
template void d3_RotationKeys<MemOverlay>(ppu_context*);
