// D3FN 001B2B10 DistanceToShadowMap ret=f1 unused=r3 depth=3
// UDominantDirectionalLightComponent: how far a sphere is from what the light's shadow map says is lit, at most f1.
// r3 the light, r4 the sphere's bounds, r6 set: all of the map counts; not set: the search ends at 0. r8: where to put
// whether the light reaches. The map is a grid of 16-bit heights in the light's space.
#include "d3/v4.h"
#include "d3/vec3_exact.h"

namespace {
enum : uint32_t {
    kToLight = 0x190,       // a matrix
    kLow = 0x210,           // the map's box
    kHigh = 0x21C,
    kSizeX = 0x22C,
    kSizeY = 0x230,
    kMap = 0x240,           // TArray of 16-bit heights
    kMapCount = 0x244,
};
inline int32_t to_int(float f)
{
    return f >= 2147483648.0f ? 0x7FFFFFFF : f >= -2147483648.0f ? (int32_t)f : INT32_MIN;
}
}  // namespace

template <class M> void d3_DistanceToShadowMap(ppu_context* ctx)
{
    using d3v::fma1;
    const uint32_t light = (uint32_t)ctx->gpr[3], at = (uint32_t)ctx->gpr[4], all = (uint32_t)ctx->gpr[6], reach = (uint32_t)ctx->gpr[8];
    const float zero = d3_rf<M>(0x001B2AF8);
    if ((int32_t)M::r32(light + kMapCount) <= 0) {
        M::w32(reach, M::r32(M::r32(light + 0x4C) + 0xB0) >> 13 & 1);
        ctx->fpr[1] = zero;
        return;
    }
    M::w32(reach, 1);
    float best = (float)ctx->fpr[1];
    const float most = best;
    const float bx = d3_rf<M>(at), by = d3_rf<M>(at + 4), bz = d3_rf<M>(at + 8), radius = d3_rf<M>(at + 0x18);
    auto row = [&](uint32_t c) { return d3_rf<M>(light + kToLight + c); };
    const float z = fma1(bz, row(0x28), fma1(bx, row(8), by * row(0x18))) + row(0x38);
    const float x = fma1(bz, row(0x20), fma1(bx, row(0), by * row(0x10))) + row(0x30);
    const float y = fma1(bz, row(0x24), fma1(bx, row(4), by * row(0x14))) + row(0x34);
    const float zlow = d3_rf<M>(light + kLow + 8);
    ctx->fpr[1] = zero;
    if (!(z + radius >= zlow)) return;
    const float zhigh = d3_rf<M>(light + kHigh + 8);
    const int32_t nx = (int32_t)M::r32(light + kSizeX), ny = (int32_t)M::r32(light + kSizeY);
    const float xlow = d3_rf<M>(light + kLow), ylow = d3_rf<M>(light + kLow + 4);
    const float xsize = d3_rf<M>(light + kHigh) - xlow, ysize = d3_rf<M>(light + kHigh + 4) - ylow;
    const float one = d3_rf<M>(0x001B2AFC), cell = d3_rf<M>(0x001B2B00);
    const float fx = (float)nx, fy = (float)ny, rx = one / xsize, ry = one / ysize;
    const float cx = xsize / fx, cy = ysize / fy;
    const float diagonal = __builtin_sqrtf(fma1(cx, cx, cy * cy));
    auto column = [&](float v) { return to_int(fx * (v - xlow) * rx); };
    auto line = [&](float v) { return to_int(fy * (v - ylow) * ry); };
    const int32_t x0v = column((x - radius) - most), x1v = column((x + radius) + most);
    const int32_t y0v = line((y - radius) - most), y1v = line((y + radius) + most);
    const int32_t x0 = x0v >= 0 ? x0v : 0, x1 = x1v > nx - 1 ? nx - 1 : x1v;
    const int32_t y0 = y0v >= 0 ? y0v : 0, y1 = y1v > ny - 1 ? ny - 1 : y1v;
    if (x1 <= x0 || y1 <= y0) return;
    const uint32_t map = M::r32(light + kMap);
    const float unit = d3_rf<M>(0x001B2B04);
    const float zspan = zhigh - zlow;
    const float wx = (float)(nx - 1), wy = (float)(ny - 1);
    const double slack = (double)diagonal * (double)cell;                /* exact: fnmsubs of it rounds once, as here */
    if ((int32_t)((uint32_t)(x1 - x0) * (uint32_t)(y1 - y0)) > 25) {     /* many: look below the middle first */
        const int32_t cxv = column(x), cyv = line(y);
        const int32_t ix = cxv < 0 ? 0 : cxv < nx - 1 ? cxv : nx - 1, iy = cyv < 0 ? 0 : cyv < ny - 1 ? cyv : ny - 1;
        const uint32_t index = (uint32_t)iy * (uint32_t)nx + (uint32_t)ix;
        const float h = fma1((float)M::r16(map + index * 2) * unit, zspan, zlow);
        const float dz = d3v::pick(z - h, h, z) - z;
        const float dx = fma1((float)ix / wx, xsize, xlow) - x, dy = fma1((float)iy / wy, ysize, ylow) - y;
        float d = __builtin_sqrtf(fma1(dz, dz, fma1(dx, dx, dy * dy)));
        d = (float)-(slack - (double)d);
        d = d - radius;
        d = d3v::pick(d, d, zero);
        double eps;
        const uint64_t u = M::r64(0x001B2B08);
        memcpy(&eps, &u, 8);
        if (!((double)d >= eps)) return;
    }
    uint32_t first = (uint32_t)y0 * (uint32_t)nx;
    const V4 vx = v4_splat(x), vz = v4_splat(z), vr = v4_splat(radius);
    for (int32_t j = y0; j <= y1; j++, first += (uint32_t)nx) {
        if (!(best > zero) && !all) break;
        float dy = fma1((float)j / wy, ysize, ylow) - y;
        dy = dy * dy;
        uint32_t p = map + (first + (uint32_t)x0) * 2;
        int32_t i = x0;
        auto four = [&](const uint8_t* raw) {
            const V4i hv = {raw[0] << 8 | raw[1], raw[2] << 8 | raw[3], raw[4] << 8 | raw[5], raw[6] << 8 | raw[7]};
            const V4 h = v4_madd2(__builtin_convertvector(hv, V4) * v4_splat(unit), v4_splat(zspan), v4_splat(zlow));
            const V4i iv = {i, i + 1, i + 2, i + 3};
            const V4 dx = v4_madd2(__builtin_convertvector(iv, V4) / v4_splat(wx), v4_splat(xsize), v4_splat(xlow)) - vx;
            const V4 dz = v4_sel(vz, h, (V4u)(vz - h >= (V4){0, 0, 0, 0})) - vz;
            const V4 d = v4_sqrt(v4_madd2(dz, dz, v4_madd2(dx, dx, v4_splat(dy))));
            const V4 e = v4_neg(v4_madd2(v4_splat(diagonal), v4_splat(cell), v4_neg(d))) - vr;
            return v4_sel(v4_splat(zero), e, (V4u)(e >= (V4){0, 0, 0, 0}));
        };
        for (; i + 3 <= x1; i += 4, p += 8) {
            if (!(best > zero) && !all) break;
            uint8_t raw[8] = {};
            V4 d;
            if constexpr (!M::overlay) {
                M::rd(p, raw, 8);
                d = four(raw);
            }
            for (uint32_t k = 0; k < 4; k++) {
                if (!(best > zero) && !all) break;
                if constexpr (M::overlay) {          /* the check: read no height before its turn, as the original does */
                    M::rd(p + k * 2, raw + k * 2, 2);
                    d = four(raw);
                }
                best = (double)d[k] - (double)best >= 0.0 ? best : d[k];
            }
        }
        for (; i <= x1; i++, p += 2) {
            if (!(best > zero) && !all) break;
            const float h = fma1((float)M::r16(p) * unit, zspan, zlow);
            const float dz = d3v::pick(z - h, h, z) - z;
            const float dx = fma1((float)i / wx, xsize, xlow) - x;
            float d = __builtin_sqrtf(fma1(dz, dz, fma1(dx, dx, dy)));
            d = (float)-(slack - (double)d) - radius;
            d = d3v::pick(d, d, zero);
            best = (double)d - (double)best >= 0.0 ? best : d;
        }
    }
    ctx->fpr[1] = best;
}
template void d3_DistanceToShadowMap<MemDirect>(ppu_context*);
template void d3_DistanceToShadowMap<MemOverlay>(ppu_context*);
