// D3FN 008B5718 SetRasterizerState ret=none unused=r3 depth=2
// Set the rasterizer state: { fill mode, cull mode, float depth bias, float slope bias }. The guest emits each register's
// words through a routine of its own (E1DB80, E1D260, E1D3A8, E1D43C, E1D2F4, E1DE64).
#include "d3/gcm.h"

D3_LIFTED_DECL(008B5718);

namespace {
enum : uint32_t {
    kFill = 0x0199E71C,
    kCull = 0x0199E728,
    kCulls = 0x01A2A7D8,        // is anything culled; then (16 bits) which side
    kBias = 0x01A12AF8,         // added to every depth bias
    kSmall = 0x008B266C,        // in the code: the smallest bias that counts, and what it is multiplied with
};
}  // namespace

template <class M> void d3_SetRasterizerState(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint32_t c = M::r32(gcm::kContext);
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, 52)) return D3_LIFTED(M, ctx, 008B5718);
    const uint32_t cull = M::r32(s + 4), side = M::r32(kCull + cull * 4), fill = M::r32(kFill + M::r32(s) * 4);
    M::w32(kCulls, cull != 0);
    M::w16(kCulls + 4, (uint16_t)side);
    M::w32(at, 0x0004183C);
    M::w32(at + 4, cull != 0);
    M::w32(at + 8, 0x00041834);
    M::w32(at + 12, side);
    M::w32(at + 16, 0x00041828);
    M::w32(at + 20, fill);
    M::w32(at + 24, 0x0004182C);
    M::w32(at + 28, fill);
    const float slope = d3_rf<M>(s + 0xC), bias = d3_rf<M>(s + 8), small = d3_rf<M>(kSmall);
    const bool any = __builtin_fabsf(slope) > small || !(__builtin_fabsf(bias) <= small);
    at += 32;
    if (any) {
        M::w32(at, 0x00080A78);
        M::w32(at + 4, M::r32(s + 0xC));
        d3_wf<M>(at + 8, (bias + d3_rf<M>(kBias)) * d3_rf<M>(kSmall + 4));
        at += 12;
    }
    M::w32(at, 0x00040A68);
    M::w32(at + 4, any);
    M::w32(c + gcm::kCurrent, at + 8);
}
template void d3_SetRasterizerState<MemDirect>(ppu_context*);
template void d3_SetRasterizerState<MemOverlay>(ppu_context*);
