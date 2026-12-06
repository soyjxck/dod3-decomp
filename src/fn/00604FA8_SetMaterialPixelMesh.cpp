// D3FN 00604FA8 SetMaterialPixelMesh ret=none unused=r3,f1 depth=3
// A material pixel shader's parameters for one mesh: (shader's parameters, pixel shader, primitive or null, mesh, element,
// view, is it the back face). The transforms and what belongs to the primitive (01216640, inlined), the screen to world
// constants (00187EE0, inlined), which way the surface faces, and more that few shaders have. In the fight almost no
// shader has any of them: what it costs is finding that out.
#include "d3/gcm.h"             // D3_LIFTED
#include "d3/pixel_constants.h"
#include "d3/vec3_exact.h"

D3_LIFTED_DECL(00604FA8);

namespace {
enum : uint32_t {
    kSide = 0x00604F98,         // in the code, never written: what the facing constant is, flipped or not
    kFloats = 0x003A9A80,       // 0, 1, 1e-8, 0.5
    kDepth = 0x00089B90,        // two floats, the second 1: the range of the screen to world constants
    kScreen = 0x01A248C8,       // the scene's buffer: width, height
};
}  // namespace

template <class M> void d3_SetMaterialPixelMesh(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], prim = (uint32_t)ctx->gpr[5], mesh = (uint32_t)ctx->gpr[6];
    const uint32_t view = (uint32_t)ctx->gpr[8];
    const auto has = [p](uint32_t at) -> uint32_t { return M::r16(p + at + 2); };
    // what asks the primitive through its virtual functions, and the fading: the lifted body does all of it
    uint32_t rare = has(0xA8), own = 0;
    if (prim) {
        rare |= has(0x2C) | has(0x30) | has(0x34) | has(0x98) | has(0xA0) | has(0xA4) | has(0xBC);
        own = has(0x24) | has(0x20) | has(0x28);
    }
    const uint32_t camera = has(0x1C);
    if (camera && prim && M::r32(view + 0x508)) rare = 1;
    if (rare) return D3_LIFTED(M, ctx, 00604FA8);

    bool set = false;
    if (own | camera) {
        uint32_t w[4];
        if (has(0x24) && prim) {
            const uint32_t light = M::r32(prim + 0xC);
            for (uint32_t i = 0; i < 3; i++) w[i] = light ? M::r32(light + 0x54 + i * 4) : 0;
            set |= pxc::set<M>(p + 0x24, 12, w);
        }
        if (prim && has(0x20)) {
            for (uint32_t i = 0; i < 3; i++) w[i] = M::r32(prim + 0x3C + i * 4);
            w[3] = M::r32(prim + 0x54);
            set |= pxc::set<M>(p + 0x20, 16, w);
        }
        if (camera) {
            w[0] = w[1] = w[2] = 0;
            if (prim) {
                w[0] = M::r32(view + 0x25C);
                w[1] = M::r32(view + 0x260);
                w[2] = M::r32(kFloats);
            }
            set |= pxc::set<M>(p + 0x1C, 12, w);
        }
    }
    const uint32_t to_world = has(0), to_local = has(4);
    if ((to_world | to_local) || (own && has(0x28))) {
        const uint32_t elements = M::r32(mesh + 0xB0);
        const uint32_t element = (elements ? elements : mesh) + (uint32_t)ctx->gpr[7] * 176;
        if (own && has(0x28)) {
            d3v::V3 v = d3v::rd3<M>(element + 0x20);
            d3v::safe_normal(d3_rf<M>(kFloats + 4), d3_rf<M>(kFloats + 8), d3_rf<M>(kFloats), d3_rf<M>(kFloats + 12), v);
            uint32_t w[3] = { pxc::bits(v.x), pxc::bits(v.y), pxc::bits(v.z) };
            for (uint32_t i = 0; i < 3; i++)
                if ((w[i] & 0x7FFFFFFF) > 0x7F800000) w[i] = 0x7FC00000;       // an infinite axis: the PowerPC's NaN
            set |= pxc::set<M>(p + 0x28, 12, w);
        }
        set |= pxc::set<M>(p, 64, element);
        set |= pxc::set<M>(p + 4, 64, element + 64);
    }
    if (has(0x38) | has(0x3C)) {
        const uint32_t v = view + 0x174;
        const float one = d3_rf<M>(kDepth + 4), least = d3_rf<M>(kDepth);
        const float z = d3_rf<M>(v + 0x10), y = d3_rf<M>(v + 0xC), x = d3_rf<M>(v + 0x14);
        const float below = (double)z - (double)one >= 0.0 ? one : z;
        uint32_t w[4] = { M::r32(v), pxc::bits(one / d3_rf<M>(v + 4)), M::r32(v + 8), pxc::bits((double)z - (double)least >= 0.0 ? below : least) };
        set |= pxc::set<M>(p + 0x38, 16, w);
        w[0] = pxc::bits(d3v::pick(y - one, one, y));
        w[1] = pxc::bits(d3v::pick(x - one, one, x));
        w[2] = pxc::bits(one / (float)(double)M::r32(kScreen));
        w[3] = pxc::bits(one / (float)(double)M::r32(kScreen + 4));
        set |= pxc::set<M>(p + 0x3C, 16, w);
    }
    if (has(0x8C)) {
        const uint32_t flipped = (M::r32(view + 0x4C4) != 0) ^ (M::r32(mesh + 0xD8) >> 30 & 1) ^ ((uint32_t)ctx->gpr[9] != 0);
        const uint32_t side = M::r32(kSide + (flipped ? 0 : 4));
        set |= pxc::set<M>(p + 0x8C, 4, &side);
    }
    if (has(0x94)) {
        uint32_t w[2] = { 0xC7800000, 0x47800000 };
        const uint32_t flags = M::r32(mesh + 0xD8);
        if (flags >> 16 & 1)
            if (const uint32_t decal = M::r32(mesh + 0xDC))
                if (!(M::r32(decal + 0x1A0) >> 22 & 1) && !(flags >> 27 & 1)) {
                    w[0] = M::r32(decal + 0xE0);
                    w[1] = M::r32(decal + 0xE4);
                }
        set |= pxc::set<M>(p + 0x94, 8, w);
    }
    if (set) pxc::mark<M>();
}
template void d3_SetMaterialPixelMesh<MemDirect>(ppu_context*);
template void d3_SetMaterialPixelMesh<MemOverlay>(ppu_context*);
