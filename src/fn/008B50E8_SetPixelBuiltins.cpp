// D3FN 008B50E8 SetPixelBuiltins ret=none unused=r3,f1 depth=1
// Pixel shader constants that come from the view: (view, -, where for the screen position, where for the other vector,
// where for the size). Each "where" is { u16 byte offset, u16 bytes }, or null. Into the block the next draw takes
// (8AF3D4 does the same), and marked.
#include "d3/gcm.h"         // D3_LIFTED

D3_LIFTED_DECL(008B50E8);

namespace {
enum : uint32_t { kConstants = 0x01A53C00, kDirty = 0x01A2A7E0 };

template <class M> inline void mark() { M::w64(kDirty, M::r64(kDirty) | 8); }

template <class M> inline void copy(uint32_t where, uint32_t from)
{
    const uint32_t bytes = M::r16(where + 2);
    if (!bytes) return;
    uint32_t to = kConstants + (M::r16(where) & ~15u);
    if (bytes > 12) M::move(to, from, 16);
    else
        for (int32_t n = (int32_t)bytes; n > 0; n -= 4, to += 4, from += 4) M::w32(to, M::r32(from));
    mark<M>();
}
}  // namespace

template <class M> void d3_SetPixelBuiltins(ppu_context* ctx)
{
    const uint32_t view = (uint32_t)ctx->gpr[3];
    // The third one: the guest fills its vector at r1+30 and copies from r1+40, so what arrives is what the stack held.
    // No recorded call has it; the lifted body does it.
    if (const uint32_t w = (uint32_t)ctx->gpr[7])
        if (M::r16(w + 2)) return D3_LIFTED(M, ctx, 008B50E8);
    if (const uint32_t w = (uint32_t)ctx->gpr[5]) copy<M>(w, view + 1232);
    if (const uint32_t w = (uint32_t)ctx->gpr[6]) copy<M>(w, view + 1248);
}
template void d3_SetPixelBuiltins<MemDirect>(ppu_context*);
template void d3_SetPixelBuiltins<MemOverlay>(ppu_context*);
