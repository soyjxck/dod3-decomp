// D3FN 0109D66C ExecIsConsoleBuild ret=none depth=2 state=wip
// AWorldInfo::execIsConsoleBuild (world info, stack, result): the optional console type (a byte in the frame at 0x70,
// 0 by default; the skipped-parameter flag 2 of 019AD608 cleared first) evaluated through GNatives (019BF2F0:
// { function, this adjust } by opcode; an odd function value is a virtual slot + 1), P_FINISH, then *result =
// 005323BC (world info, type).
// D3ALSO 005323BC
#include "cpu/decomp.h"

template <class M> void d3_ExecIsConsoleBuild(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], st = (uint32_t)ctx->gpr[4], result = (uint32_t)ctx->gpr[5];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0x90);
    M::w8(sp + 0x70, 0);
    const uint32_t code = M::r32(st + 0x18);
    M::w32(0x019AD608, M::r32(0x019AD608) & ~2u);
    M::w32(st + 0x18, code + 1);
    const uint32_t op = M::r8(code);
    uint32_t fn = M::r32(0x019BF2F0 + op * 8u);
    const uint32_t obj = M::r32(st + 0x14) + M::r32(0x019BF2F4 + op * 8u);
    if (fn & 1) fn = M::r32(M::r32(obj) + fn - 1);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = obj;
    ctx->gpr[4] = st;
    ctx->gpr[5] = (uint64_t)sp + 0x70;
    d3_icall<M>(ctx, M::r32(fn));
    M::w32(st + 0x18, M::r32(st + 0x18) + 1);
    ctx->gpr[3] = self;
    ctx->gpr[4] = M::r8(sp + 0x70);
    D3_CALL(M, ctx, 005323BC);
    ctx->gpr[1] = entry;
    M::w32(result, (uint32_t)ctx->gpr[3]);
}
template void d3_ExecIsConsoleBuild<MemDirect>(ppu_context*);
template void d3_ExecIsConsoleBuild<MemOverlay>(ppu_context*);
