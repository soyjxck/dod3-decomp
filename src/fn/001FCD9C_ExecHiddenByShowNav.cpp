// D3FN 001FCD9C ExecHiddenByShowNav ret=none depth=2 state=wip
// AActor::execShouldBeHiddenBySHOW_NavigationNodes (actor, stack, result): P_FINISH, then *result = its slot 0x16C.
#include "cpu/decomp.h"

template <class M> void d3_ExecHiddenByShowNav(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4], res = (uint32_t)ctx->gpr[5];
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    const uint32_t code = M::r32(M::r32(M::r32(s) + 0x16C));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x80;
    ctx->gpr[3] = s;
    ctx->gpr[4] = code;
    d3_icall<M>(ctx, code);
    ctx->gpr[1] = sp;
    M::w32(res, (uint32_t)ctx->gpr[3]);
}
template void d3_ExecHiddenByShowNav<MemDirect>(ppu_context*);
template void d3_ExecHiddenByShowNav<MemOverlay>(ppu_context*);
