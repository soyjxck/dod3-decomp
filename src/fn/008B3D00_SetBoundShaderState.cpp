// D3FN 008B3D00 SetBoundShaderState ret=none unused=r3 depth=2
// Set the vertex declaration, the vertex shader and the pixel shader: takes a reference on the new ones and drops the
// old ones', marks vertex streams (1, 2) and pixel shader (8) as changed, and for a new vertex shader writes its program
// (E1EC58 in the guest) and the constants that come with it (E1EFD4).
#include "d3/gcm.h"

D3_LIFTED_DECL(008B3D00);

namespace {
enum : uint32_t {
    kDeclaration = 0x01A2A684,
    kVertexShader = 0x0199E754,
    kPixelShader = 0x01A2A680,
    kDirty = 0x01A2A7E0,
};

// The words of cellGcmSetVertexProgram for `n` instruction words at `code`. Returns the new current.
template <class M> inline uint32_t program(uint32_t at, uint32_t n, uint32_t code, uint32_t inputs, uint32_t registers)
{
    M::w32(at, 0x00081E9C);
    M::w32(at + 4, 0);
    M::w32(at + 8, 0);
    at += 12;
    for (uint32_t blocks = n >> 5; blocks; blocks--) {
        M::w32(at, 0x00800B80);
        M::move(at + 4, code, 128);
        at += 132;
        code += 128;
    }
    if (const uint32_t rest = n & 31) {
        M::w32(at, rest << 18 | 0xB80);
        at += 4;
        for (uint32_t i = 0; i < rest; i += 4, at += 16, code += 16) M::move(at, code, 16);     // whole instructions
    }
    M::w32(at, 0x00041FF0);
    M::w32(at + 4, inputs);
    M::w32(at + 8, 0x00041EF8);
    M::w32(at + 12, registers <= 32 ? 0x0020FFFF : 0x0030FFFF);
    return at + 16;
}
}  // namespace

template <class M> void d3_SetBoundShaderState(ppu_context* ctx)
{
    const uint32_t state = (uint32_t)ctx->gpr[3];
    const uint32_t decl = M::r32(state), vs = M::r32(state + 4), ps = M::r32(state + 8);
    const uint32_t old_decl = M::r32(kDeclaration), old_ps = M::r32(kPixelShader);
    // a state without a pixel shader, or a last reference dropped: the lifted body
    if (!ps) return D3_LIFTED(M, ctx, 008B3D00);
    if (old_decl && M::r32(old_decl + 4) + (old_decl == decl) == 1) return D3_LIFTED(M, ctx, 008B3D00);
    if (old_ps && old_ps != ps && M::r32(old_ps + 4) == 1) return D3_LIFTED(M, ctx, 008B3D00);
    if (M::r32(kVertexShader) != vs) {
        if (!vs) return D3_LIFTED(M, ctx, 008B3D00);
        const uint32_t c = M::r32(gcm::kContext);
        uint32_t at = M::r32(c + gcm::kCurrent);
        const uint32_t n = M::r16(vs + 0x30) * 4u, count = M::r32(vs + 0x28);
        if (count > 0x1000 || !gcm::room<M>(c, at, 12 + (n >> 5) * 132 + ((n & 31) ? 4 + (n & 31) * 4 : 0) + 16 + count * 24))
            return D3_LIFTED(M, ctx, 008B3D00);
        M::w32(kVertexShader, vs);
        at = program<M>(at, n, M::r32(vs + 0x20), M::r32(vs + 0x2C) & 0xFFFF, M::r16(vs + 0x32) & 0xFF);
        if (count) {
            uint32_t list = M::r32(vs + 0x34);      // 20 bytes each: which constant, its value
            for (uint32_t i = 0; i < count; i++, list += 20) {
                M::w32(at, 0x00141EFC);
                M::w32(at + 4, M::r32(list));
                M::move(at + 8, list + 4, 16);
                at += 24;
            }
        }
        M::w32(c + gcm::kCurrent, at);
    }
    if (old_decl != decl) {
        M::w32(kDeclaration, decl);
        if (decl) M::w32(decl + 4, M::r32(decl + 4) + 1);
        if (old_decl) M::w32(old_decl + 4, M::r32(old_decl + 4) - 1);
    }
    uint64_t dirty = M::r64(kDirty) | 3;
    if (old_ps != ps) {
        M::w32(kPixelShader, ps);
        M::w32(ps + 4, M::r32(ps + 4) + 1);
        if (old_ps) M::w32(old_ps + 4, M::r32(old_ps + 4) - 1);
        dirty |= 8;
    }
    M::w64(kDirty, dirty);
}
template void d3_SetBoundShaderState<MemDirect>(ppu_context*);
template void d3_SetBoundShaderState<MemOverlay>(ppu_context*);
