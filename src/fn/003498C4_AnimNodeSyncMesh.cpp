// D3FN 003498C4 AnimNodeSyncMesh ret=none depth=2 state=wip
// UAnimNode slot 0x14C (3 classes): when the node's cached value (0x48) differs from its owner's (0x3C -> 0x390), it
// takes it and the node's virtual 0x148 is called; then the node's tick tag (0xB0) set to the global at 01A185AC.
#include "cpu/decomp.h"

template <class M> void d3_AnimNodeSyncMesh(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t v = M::r32(M::r32(s + 0x3C) + 0x390);
    if (M::r32(s + 0x48) != v) {
        M::w32(s + 0x48, v);
        const uint32_t code = M::r32(M::r32(M::r32(s) + 0x148));
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x80;
        ctx->gpr[3] = s;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
    }
    M::w32(s + 0xB0, M::r32(0x01A185AC));
}
template void d3_AnimNodeSyncMesh<MemDirect>(ppu_context*);
template void d3_AnimNodeSyncMesh<MemOverlay>(ppu_context*);
