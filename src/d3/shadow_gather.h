// What falls into which shadow (00775260's walk through the scene's octree): the pieces of it.
//
//   a compact info (84 bytes) +0 scene info, +C lighting channel group, +10 origin, +1C extent, +28 radius, +34 channels,
//                  +44 flags (bit 26: casts a shadow, bit 29: lit), +48 children, +4C their number
//   a shadow       +10 its light, shortly told (+10 light, +14 group, +18 channels, +20 origin and radius, +40 flags),
//                  +60 offset, +260 frustum (planes for four at once from +80, or where +100 says; their number at +110),
//                  +530 and +534 the objects drawn into it
//   a scene info   +34 flags (bit 26: casts dynamic shadows, bit 31: a shadow on what is static), +84 and +88 its own lights
#pragma once
#include "d3/v4.h"

namespace shadows {

enum : uint32_t { kStack = 0x01A12A34 };    // the render thread's memory stack: top, end

// DefaultCalculateSlack (00010390): how many an array with room for max gets when num are needed.
inline int32_t slack(int32_t num, int32_t max, uint32_t bytes)
{
    if (max > num) {
        const uint32_t spare = (uint32_t)(max - num);
        const bool large = spare * bytes >= 0x4000u, few = (int32_t)(num * 3u) < (int32_t)(max * 2u);
        return (large || few) && (spare > 64 || num == 0) ? num : max;
    }
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int32_t n = (int32_t)(num + (uint32_t)((int32_t)(num * 3u) / 8) + 16u);
    return num <= n ? n : 0x7FFFFFFF;
}

// Memory from that stack. sp: the caller's frame.
template <class M> uint32_t stack_bytes(ppu_context* ctx, uint32_t size, uint32_t align)
{
    uint32_t p = (M::r32(kStack) + align - 1) & ~(align - 1);
    if (p + size > M::r32(kStack + 4)) {
        ctx->gpr[3] = kStack;
        ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)(size + align);
        D3_CALL(M, ctx, 0013D9C0);
        p = (M::r32(kStack) + align - 1) & ~(align - 1);
    }
    M::w32(kStack, p + size);
    return p;
}

// Room for max entries instead of what there is; the array's own words are the caller's.
template <class M> void resize(ppu_context* ctx, uint32_t& data, int32_t& max, int32_t to, int32_t filled, uint32_t bytes, uint32_t align)
{
    max = to;
    if (!to) return;
    const uint32_t old = data;
    data = stack_bytes<M>(ctx, (uint32_t)to * bytes, align);
    if (old && filled) M::move(data, old, (uint32_t)(to > filled ? filled : to) * bytes);
}

// One shadow's frustum, offset and light's sphere, in host order.
struct Caster {
    enum { kGroups = 2 };
    uint32_t ea;
    int groups;
    V4 x[kGroups], y[kGroups], z[kGroups], w[kGroups], ax[kGroups], ay[kGroups], az[kGroups];
    float offset[3], light[4];
};
template <class M> bool load(Caster& c, uint32_t s)
{
    c.ea = s;
    const int32_t planes = (int32_t)M::r32(s + 0x260 + 0x110);
    if (planes > 4 * Caster::kGroups || (s & 15)) return false;
    c.groups = planes > 0 ? (planes + 3) / 4 : 0;
    uint32_t p = M::r32(s + 0x260 + 0x100);
    if (!p) p = s + 0x260 + 0x80;
    const V4u sign = (V4u){} + (c.groups ? M::r32(0x0017E170) : 0);
    for (int g = 0; g < c.groups; g++, p += 64) {
        c.x[g] = v4_ld<M>(p), c.y[g] = v4_ld<M>(p + 16), c.z[g] = v4_ld<M>(p + 32), c.w[g] = v4_ld<M>(p + 48);
        c.ax[g] = v4_andc(c.x[g], sign), c.ay[g] = v4_andc(c.y[g], sign), c.az[g] = v4_andc(c.z[g], sign);
    }
    for (int i = 0; i < 3; i++) c.offset[i] = d3_rf<M>(s + 0x60 + i * 4);
    return true;
}
// 0017E178: does a box (half sizes without sign) touch the frustum?
inline bool touches(const Caster& c, float x, float y, float z, float ex, float ey, float ez)
{
    for (int g = 0; g < c.groups; g++) {
        const V4 d = v4_madd(v4_splat(z), c.z[g], v4_madd(v4_splat(y), c.y[g], v4_splat(x) * c.x[g])) - c.w[g];
        const V4 out = v4_madd(v4_splat(ez), c.az[g], v4_madd(v4_splat(ey), c.ay[g], v4_splat(ex) * c.ax[g]));
        if (v4_bits((V4u)(d > out))) return false;
    }
    return true;
}

// 00608F30: does the light of a shadow reach an object? lc: the light's short description, sp as at the original's entry.
template <class M> bool lit_by(ppu_context* ctx, uint64_t sp, uint32_t lc, uint32_t comp, uint32_t flags)
{
    const V4 light = v4_ld<M>(lc + 16);
    const float dx = light[0] - d3_rf<M>(comp + 16), dy = light[1] - d3_rf<M>(comp + 20), dz = light[2] - d3_rf<M>(comp + 24);
    const float reach = light[3] + d3_rf<M>(comp + 40);
    if (dx * dx + (dy * dy + dz * dz) > reach * reach) return false;
    if (!(flags >> 29 & 1)) return false;
    const uint32_t prim = M::r32(comp), li = M::r32(lc);
    bool grouped = false;
    const uint8_t type = M::r8(li + 0x158);
    const bool dominant = type == 3 || type == 5 || type == 7;
    bool known = false;
    if (!(flags >> 25 & 1) && M::r32(0x01A12DB4) && (M::r32(li + 0x144) >> 19 & 1) &&
        !(dominant && M::r32(li + 4) == M::r32(prim + 0x84)) && M::r32(li + 0x134) == 0)
        grouped = known = true;
    if (!known && dominant) {
        if (!(M::r32(prim + 0x34) >> 8 & 1)) grouped = true;
        else {
            const uint32_t own = M::r32(prim + 0x84);
            grouped = own != 0 && M::r32(li + 4) != own;
        }
    }
    uint32_t group = M::r32(comp + 0xC);
    const uint32_t wanted = M::r32(lc + 4);
    if (!wanted && !grouped && !(M::r32(lc + 0x30) >> 27 & 1)) group = 0;
    if (group != wanted) return false;
    if (!(M::r32(lc + 8) & M::r32(comp + 0x34) & 0x7FFFFFFFu)) return false;
    ctx->gpr[1] = sp - 0x90;
    ctx->gpr[3] = li;
    ctx->gpr[4] = comp + 16;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(li) + 0x28)));
    ctx->gpr[1] = sp;
    const uint32_t now = M::r32(lc);
    if (!(uint32_t)ctx->gpr[3]) return false;
    if (!(M::r32(prim + 0x34) >> 21 & 1) && !(M::r32(lc + 0x30) >> 31)) return false;
    const uint32_t only = M::r32(prim + 0x88);
    if (only) return only == M::r32(now + 4);
    return !(M::r32(now + 0x144) >> 20 & 1);
}

}  // namespace shadows
