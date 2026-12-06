// The C library's atan2f (00A8C07C, with atan 00A8B824) and roundf (00A8B574), on ordinary numbers.
#pragma once
#include "cpu/decomp.h"
#include "d3/v4.h"
#include <math.h>

namespace angle {

inline float fma1(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
inline uint32_t bits(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
inline bool ordinary(float f) { return (bits(f) & 0x7F800000u) != 0x7F800000u; }

// The angle of a slope t >= 0; `part` says which eighth of the circle: 1 is set here, 2 turns the sign of t, 8 that of the
// result, and the low three bits choose what is added.
template <class M> inline float arc(float t, uint32_t part)
{
    if (t > d3_rf<M>(0x019790FC)) {
        const float k = d3_rf<M>(0x01979100), one = d3_rf<M>(0x01979104);
        part |= 1;
        t = fma1(t, k, -one) / (t + k);
    }
    const float small = d3_rf<M>(0x019AC948);
    if (-small > t || t > small) {
        const float z = t * t, d = fma1(z, fma1(z, d3_rf<M>(0x01979110), d3_rf<M>(0x01979114)), d3_rf<M>(0x01979104));
        t = fma1(t * z, d3_rf<M>(0x0197910C), t) / d;
    }
    if (part & 2) t = -t;
    t = t + d3_rf<M>(0x01624384 + (part & 7) * 4);
    return part & 8 ? -t : t;
}

// atan2f of two ordinary numbers.
template <class M> inline float atan2(float y, float x)
{
    uint32_t part = 0;
    if (bits(y) >> 31) {
        y = -y;
        part = 8;
    }
    if (bits(x) >> 31) {
        x = -x;
        part ^= 6;
    }
    if (x < y) return arc<M>(x / y, part ^ 2);
    return arc<M>(x == 0.0f ? d3_rf<M>(0x019791D4) : y / x, part);
}

// roundf of an ordinary number: half added away from zero, then cut. False: the check changed the library's table of masks.
template <class M> inline bool round(float& f)
{
    if (f == 0.0f) return true;
    const float half = d3_rf<M>(0x019790F0);
    f = f < d3_rf<M>(0x019790F4) ? f - half : f + half;
    if constexpr (M::overlay) {
        const int32_t n = 150 - (int32_t)(bits(f) >> 23 & 255);
        if (!ordinary(f)) return false;
        if (f != 0.0f && n > 0 && n <= 23)
            if (M::r16(0x016243A4 + (uint32_t)(n & 15) * 2) != (1u << (n & 15)) - 1u || M::r32(0x016243C4 + (uint32_t)(n >> 4) * 4) != (uint32_t)(1 - (n >> 4)))
                return false;
    }
    f = __builtin_truncf(f);
    return true;
}

inline uint32_t to_int(float f)
{
    if (f != f) return 0x80000000u;
    if (f >= 2147483648.0f) return 0x7FFFFFFFu;
    if (f < -2147483648.0f) return 0x80000000u;
    return (uint32_t)(int32_t)f;
}

}  // namespace angle
