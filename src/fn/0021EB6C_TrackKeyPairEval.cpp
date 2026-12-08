// D3FN 0021EB6C TrackKeyPairEval ret=none depth=2 state=wip
// vt_0164EC08 slot 0x8 (-, &out, track, key, -, e, f1 = t): out's two 16-byte halves set to the vector at 01A11EC0
// (lvx/stvx: 16-byte aligned blocks), then with t over the track's 0x68 (fdivs) and the key's pair { a, b } (0xB8, 8
// bytes each): 0021DDD0 (out, track, a, a, b, e, t, t/len) and 0021CC40 (out, track, b, ..., e, t, t/len).
// D3ALSO 0021DDD0 0021CC40
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_TrackKeyPairEval(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[4], tr = (uint32_t)ctx->gpr[5], key = (uint32_t)ctx->gpr[6];
    const uint64_t e = ctx->gpr[8];
    const double t = ctx->fpr[1];
    M::move(out & ~15u, 0x01A11EC0, 16);
    M::move((out + 16) & ~15u, 0x01A11EC0, 16);
    const double u = ppud::divs(t, (double)d3_rf<M>(tr + 0x68));
    const uint32_t pr = M::r32(tr + 0xB8) + key * 8u;
    const uint32_t a = M::r32(pr), b = M::r32(pr + 4);
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    ctx->gpr[3] = out;
    ctx->gpr[4] = tr;
    ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)a;
    ctx->gpr[6] = a;
    ctx->gpr[7] = b;
    ctx->fpr[1] = t;
    ctx->fpr[2] = u;
    D3_CALL(M, ctx, 0021DDD0);
    ctx->gpr[3] = out;
    ctx->gpr[4] = tr;
    ctx->gpr[5] = (uint64_t)(int64_t)(int32_t)b;
    ctx->gpr[8] = e;
    ctx->fpr[1] = t;
    ctx->fpr[2] = u;
    D3_CALL(M, ctx, 0021CC40);
    ctx->gpr[1] = sp;
}
template void d3_TrackKeyPairEval<MemDirect>(ppu_context*);
template void d3_TrackKeyPairEval<MemOverlay>(ppu_context*);
