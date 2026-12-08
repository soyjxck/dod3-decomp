// D3FN 0034AD8C CopyBoneAtoms ret=none state=wip
// (out bones, indices, source): for each bone index (a byte array: data, count), the source bone (80 bytes each) gives
// the output bone (32 bytes each): its quadword at 16 as is, then the 16 bytes at 32, read as the original's unaligned
// load does (aligned blocks at +32 and +43, permuted), with the bits of the mask at 01A57110 taken from the
// constant at 015FBED0 (vsel).
#include "cpu/decomp.h"

template <class M> void d3_CopyBoneAtoms(ppu_context* ctx)
{
    const uint32_t outp = (uint32_t)ctx->gpr[3], list = (uint32_t)ctx->gpr[4], srcp = (uint32_t)ctx->gpr[5];
    for (int32_t i = 0; i < (int32_t)M::r32(list + 4); i++) {
        const uint32_t idx = M::r8(M::r32(list) + (uint32_t)i);
        const uint32_t s = M::r32(srcp) + idx * 80u, d = M::r32(outp) + idx * 32u;
        uint8_t q[16], a[16], b[16], c[16], m[16];
        M::rd((s + 16) & ~15u, q, 16);
        M::wr(d & ~15u, q, 16);
        const uint32_t at = s + 32, k = at & 15;
        M::rd(at & ~15u, a, 16);
        M::rd((s + 43) & ~15u, b, 16);
        M::rd(0x015FBED0, c, 16);
        M::rd(0x01A57110, m, 16);
        for (uint32_t j = 0; j < 16; j++) {
            const uint8_t v = k + j < 16 ? a[k + j] : b[k + j - 16];
            q[j] = (uint8_t)((v & ~m[j]) | (c[j] & m[j]));
        }
        M::wr((d + 16) & ~15u, q, 16);
    }
}
template void d3_CopyBoneAtoms<MemDirect>(ppu_context*);
template void d3_CopyBoneAtoms<MemOverlay>(ppu_context*);
