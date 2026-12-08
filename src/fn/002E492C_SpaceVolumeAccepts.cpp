// D3FN 002E492C SpaceVolumeAccepts ret=r3 depth=2 state=wip
// ASqex03SpaceMaterialVolume slot 0x1B4 (volume, component, actor, flags): with flag 0x20000000 of 0x1F0 the actor must
// exist and its slot 0x2FC answer non-zero, else 0. Then: with bit 0x800000 of 0xAC, 1 for flag 0x80, else 0; without
// it, 0 unless flag 0x8; with flag 0x20, 1 when 0xB4's top bit or (0xB0 bit 0 and the component's 0x4000000 of 0x12C);
// else 1 without flag 0x40, or with an actor what 002D7018 (actor, volume, component) says.
// D3ALSO 002D7018
#include "cpu/decomp.h"

template <class M> void d3_SpaceVolumeAccepts(ppu_context* ctx)
{
    const uint32_t v = (uint32_t)ctx->gpr[3], comp = (uint32_t)ctx->gpr[4], actor = (uint32_t)ctx->gpr[5];
    const uint32_t fl = (uint32_t)ctx->gpr[6];
    const uint64_t sp = ctx->gpr[1];
    if (M::r32(v + 0x1F0) >> 29 & 1) {
        if (!actor) {
            ctx->gpr[3] = 0;
            return;
        }
        const uint32_t code = M::r32(M::r32(M::r32(actor) + 0x2FC));
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = actor;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        if (!(int32_t)ctx->gpr[3]) {
            ctx->gpr[3] = 0;
            return;
        }
    }
    uint32_t r;
    if (M::r32(v + 0xAC) >> 23 & 1)
        r = fl & 0x80 ? 1 : 0;
    else if (!(fl & 0x8))
        r = 0;
    else if (fl & 0x20)
        r = (M::r32(v + 0xB4) >> 31) || ((M::r32(v + 0xB0) & 1) && (M::r32(comp + 0x12C) >> 26 & 1)) ? 1 : 0;
    else if (!(fl & 0x40))
        r = 1;
    else if (!actor)
        r = 0;
    else {
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = actor;
        ctx->gpr[4] = v;
        ctx->gpr[5] = comp;
        D3_CALL(M, ctx, 002D7018);
        ctx->gpr[1] = sp;
        r = (int32_t)ctx->gpr[3] ? 1 : 0;
    }
    ctx->gpr[3] = r;
}
template void d3_SpaceVolumeAccepts<MemDirect>(ppu_context*);
template void d3_SpaceVolumeAccepts<MemOverlay>(ppu_context*);
