// D3FN 00251938 LocalVertexFactorySetMesh ret=r3,f1 depth=2
// A mesh's vertex shader constants: (parameters, shader, mesh element, index, view). Its matrix moved by the view's
// translation, the sign of its determinant, and the inverse matrix, each where the shader uses it. The three lots of words
// go into the command buffer at once; the lifted body runs where there is not enough room or a size is odd.
#include "d3/vec3_exact.h"
#include "d3/vertex_constants.h"
#include "d3/ppu_double.h"

D3_LIFTED_DECL(00251938);

namespace {
inline uint32_t capped(uint32_t n, uint32_t most) { return n < most ? n : most; }
inline float msub(float a, float c, float b) { return d3v::fma1(a, c, -b); }

template <class M> inline float determinant(uint32_t m)
{
    const float m0 = d3_rf<M>(m), m1 = d3_rf<M>(m + 4), m2 = d3_rf<M>(m + 8);
    const float m4 = d3_rf<M>(m + 0x10), m5 = d3_rf<M>(m + 0x14), m6 = d3_rf<M>(m + 0x18);
    const float m8 = d3_rf<M>(m + 0x20), m9 = d3_rf<M>(m + 0x24), m10 = d3_rf<M>(m + 0x28);
    const float a = msub(m1, m10, m2 * m9), b = msub(m5, m10, m6 * m9), c = msub(m1, m6, m2 * m5);
    return d3v::fma1(m8, c, msub(m0, b, m4 * a));
}

template <class M> inline bool set_mesh(uint32_t params, uint32_t element, uint32_t index, uint32_t view)
{
    const uint32_t size1 = capped(M::r16(params + 6), 64), size2 = capped(M::r16(params + 0xA), 4), size3 = capped(M::r16(params + 0xE), 64);
    if ((size1 | size3) & 15 || size2 & 3) return false;
    const uint32_t bytes = (size1 ? size1 + 8 : 0) + (size2 ? 24 : 0) + (size3 ? size3 + 8 : 0);
    const uint32_t c = M::r32(gcm::kContext);
    uint32_t at = M::r32(c + gcm::kCurrent);
    if (!gcm::room<M>(c, at, bytes)) return false;

    const uint32_t many = M::r32(element + 0xB0);       /* several elements: a list, else the one */
    const uint32_t m = (many ? many : element) + index * 176;
    auto head = [&](uint32_t size, uint32_t where) {
        M::w32(at, ((size / 4 + 1) << 18) | 0x1EFC);
        M::w32(at + 4, where >> 4);
        at += 8;
    };
    if (size1) {
        head(size1, M::r16(params + 4));
        uint32_t w[16];
        M::rd(m, w, 48);
        for (uint32_t i = 0; i < 3; i++) {
            const float f = d3_rf<M>(m + 0x30 + 4 * i) + d3_rf<M>(view + 0x250 + 4 * i);
            uint32_t v;
            memcpy(&v, &f, 4);
            w[12 + i] = __builtin_bswap32(v);
        }
        M::rd(m + 0x3C, w + 15, 4);
        if (__builtin_expect(size1 == 64, 1)) M::wr(at, w, 64);
        else M::wr(at, w, size1);
        at += size1;
    }
    if (size2) {
        const float f = determinant<M>(m);
        const uint32_t v = M::r32(f >= 0.0f ? 0x0025192C : 0x00251930);
        head(16, M::r16(params + 8));
        M::w32(vertex_constants::kBufferLast, v);
        M::move(at, vertex_constants::kBufferLast, 16);
        at += 16;
    }
    if (size3) {
        head(size3, M::r16(params + 0xC));
        if (__builtin_expect(size3 == 48, 1)) M::move(at, m + 64, 48);
        else M::move(at, m + 64, size3);
        at += size3;
    }
    if (bytes) M::w32(c + gcm::kCurrent, at);
    return true;
}
}  // namespace

template <class M> void d3_LocalVertexFactorySetMesh(ppu_context* ctx)
{
    if (!set_mesh<M>((uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[5], (uint32_t)ctx->gpr[6], (uint32_t)ctx->gpr[7]))
        D3_LIFTED(M, ctx, 00251938);
    else {
        // r3 and f1 as the original leaves them: r3 the GCM context (00E1EFD4's, after the inverse matrix) or else the
        // shader's word at 0x2C; f1 the sign word it sent, or else the matrix's x moved by the view's (all read back).
        const uint32_t params = (uint32_t)ctx->gpr[3], element = (uint32_t)ctx->gpr[5], view = (uint32_t)ctx->gpr[7];
        ctx->gpr[3] = M::r16(params + 0xE) ? M::r32(gcm::kContext) : M::r32((uint32_t)ctx->gpr[4] + 0x2C);
        if (M::r16(params + 0xA)) ctx->fpr[1] = (double)d3_rf<M>(vertex_constants::kBufferLast);
        else {
            const uint32_t many = M::r32(element + 0xB0), m = (many ? many : element) + (uint32_t)ctx->gpr[6] * 176;
            ctx->fpr[1] = ppud::adds((double)d3_rf<M>(m + 0x30), (double)d3_rf<M>(view + 0x250));
        }
    }
}
template void d3_LocalVertexFactorySetMesh<MemDirect>(ppu_context*);
template void d3_LocalVertexFactorySetMesh<MemOverlay>(ppu_context*);
