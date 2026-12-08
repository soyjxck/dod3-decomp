// D3FN 013B4B60 MeshElementSlot18 ret=none depth=2 state=wip
// vt_016E8EA8 slot 0x14 (self, a, mesh, index, x) (render thread): the mesh's 176-byte element `index` (0xB0, or
// inline at the mesh when 0) handed to slot 0x18 (self, a, element, x, its 0x98, mesh's 0xF0 -> 0x240 -> 0x40).
#include "cpu/decomp.h"

template <class M> void d3_MeshElementSlot18(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], mesh = (uint32_t)ctx->gpr[5], idx = (uint32_t)ctx->gpr[6];
    const uint32_t b = M::r32(mesh + 0xB0), e = (b ? b : mesh) + idx * 176u;
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x18));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x70;
    ctx->gpr[8] = M::r32(M::r32(M::r32(mesh + 0xF0) + 0x240) + 0x40);
    ctx->gpr[6] = ctx->gpr[7];
    ctx->gpr[7] = M::r32(e + 0x98);
    ctx->gpr[5] = e;
    ctx->gpr[9] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
}
template void d3_MeshElementSlot18<MemDirect>(ppu_context*);
template void d3_MeshElementSlot18<MemOverlay>(ppu_context*);
