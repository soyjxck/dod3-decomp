// D3FN 012D809C EntryParamBlock64 ret=r3,v2 depth=2
// vt_016BF1D8 slot 0x4 (&out, param) (render thread): with the param's index (0x1C) within its owner's (0x18) list
// (0x224, 44-byte entries, count 0x228) and the entry's object (0x18), that object's reference count (0x14) is raised
// and lowered (slot 0x2C at 0) and its slot 0x18 (&frame 0xB0, object) makes a 64-byte block, moved to the frame at
// 0x70; else the frame block gets { 0, 0, 0, 1, 0, 0, 0, 1 } at 0x70 and 0 at 0x98, the rest left as the stack holds
// it. Then the frame block goes to out (16-byte blocks, lvx/stvx alignment).
// A virtual slot, so it hands back what the original leaves on both paths: r3 0x20 (its last block offset) and v2 the
// block's first 16 bytes (as stored at out).
#include "cpu/decomp.h"

template <class M> void d3_EntryParamBlock64(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], prm = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x100);
    const uint32_t owner = M::r32(prm + 0x18), idx = M::r32(prm + 0x1C);
    uint32_t t = 0;
    if ((int32_t)idx < (int32_t)M::r32(owner + 0x228)) t = M::r32(M::r32(owner + 0x224) + idx * 44u + 0x18);
    if (t) {
        ctx->gpr[1] = fr;
        const uint32_t n = M::r32(t + 0x14);
        M::w32(t + 0x14, n + 1);
        M::w32(t + 0x14, n);
        if (!n) {
            const uint32_t code = M::r32(M::r32(M::r32(t) + 0x2C));
            ctx->gpr[3] = t;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        }
        const uint32_t code = M::r32(M::r32(M::r32(t) + 0x18));
        ctx->gpr[3] = fr + 0xB0;
        ctx->gpr[4] = t;
        ctx->gpr[5] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        M::move(fr + 0x70, fr + 0xB0, 64);
    } else {
        for (uint32_t k = 0; k < 0x20; k += 4) M::w32(fr + 0x70 + k, (k & 0xC) == 0xC ? 0x3F800000u : 0);
        M::w32(fr + 0x98, 0);
    }
    M::move(out & ~15u, fr + 0x70, 64);
    M::rd(out & ~15u, &ctx->vr[2], 16);
    ctx->gpr[3] = 0x20;
}
template void d3_EntryParamBlock64<MemDirect>(ppu_context*);
template void d3_EntryParamBlock64<MemOverlay>(ppu_context*);
