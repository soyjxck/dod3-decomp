// D3FN 0020BD80 LandscapeMicParameter ret=r3 depth=2 state=wip
// ULandscapeMaterialInstanceConstant slot 0x144 (instance, name, &out): 0 while the recursion flag 0x20000000 of 0x1E4
// is set; the value (8) of the 28-byte entry (0x238, count 0x23C) with the name (0, 64 bits), when set: *out = it, 1;
// else the parent's (0x1D0) answer through its slot 0x144, the flag set around the call; 0 without a parent.
#include "cpu/decomp.h"

template <class M> void d3_LandscapeMicParameter(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[5];
    const uint64_t name = ctx->gpr[4];
    const uint32_t fl = M::r32(s + 0x1E4);
    if (fl >> 29 & 1) {
        ctx->gpr[3] = 0;
        return;
    }
    const int32_t n = (int32_t)M::r32(s + 0x23C);
    const uint32_t data = M::r32(s + 0x238), parent = M::r32(s + 0x1D0);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = data + (uint32_t)i * 28u;
        if (M::r64(e) != name) continue;
        if (e) {
            const uint32_t v = M::r32(e + 8);
            if (v) {
                M::w32(out, v);
                ctx->gpr[3] = 1;
                return;
            }
        }
        break;
    }
    if (!parent) {
        ctx->gpr[3] = 0;
        return;
    }
    M::w32(s + 0x1E4, fl | 0x20000000u);
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0x90);
    M::w32(fr + 0x38, (uint32_t)(name >> 32));
    M::w32(fr + 0x3C, (uint32_t)name);
    ctx->gpr[1] = fr;
    ctx->gpr[3] = parent;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(parent) + 0x144)));
    ctx->gpr[1] = sp;
    M::w32(s + 0x1E4, M::r32(s + 0x1E4) & ~0x20000000u);
}
template void d3_LandscapeMicParameter<MemDirect>(ppu_context*);
template void d3_LandscapeMicParameter<MemOverlay>(ppu_context*);
