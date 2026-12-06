// D3FN 01217B98 SetMaterialVertex ret=none unused=r3,f1 depth=6
// A material's vertex shader values for a draw: (parameters, shader, the material's expressions, context, cache). In
// every recorded call the shader takes none of them, so only the cache is brought up to date; the rest is left to the
// lifted body.
#include "d3/uniform_cache.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(01217B98);

template <class M> void d3_SetMaterialVertex(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], set = (uint32_t)ctx->gpr[5], cache = (uint32_t)ctx->gpr[7];
    const uint32_t context = (uint32_t)ctx->gpr[6];
    const bool nothing = (int32_t)M::r32(self + 0x44) <= 0 && (int32_t)M::r32(self + 0x50) <= 0 && (int32_t)M::r32(self + 0x5C) <= 0 &&
                         !(M::r16(self + 0xA) | M::r16(self + 0xE) | M::r16(self + 0x1A));
    if (!nothing || !M::r32(context + 0x14)) return D3_LIFTED(M, ctx, 01217B98);
    const bool force = !M::r32(M::r32(context) + 4);
    if (!uniform_cache::run<M>(ctx, cache, set, ctx->gpr[6], force, ctx->gpr[1] - 0x110)) D3_LIFTED(M, ctx, 01217B98);
}
template void d3_SetMaterialVertex<MemDirect>(ppu_context*);
template void d3_SetMaterialVertex<MemOverlay>(ppu_context*);
