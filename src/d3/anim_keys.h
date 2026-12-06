/*
 * Compressed animation tracks, each with a header of its own (UE3's "per track
 * compression"): which keys a time falls between, for rotations (0021CC40) and
 * translations (0021DDD0).
 *
 * The header word: bits 31..28 the format, 27 a table of the keys' frames
 * follows the keys, 26..24 which of x y z are stored (or, the three as they
 * are), 23..0 the number of keys. Then the ranges (format 3: min and extent
 * for each stored one), the keys, and the table (bytes, or halfwords when the
 * sequence has more than 255 frames), aligned to 4.
 * UAnimSequence: +68 its length, +6C its frames, +C4 the stream.
 */
#pragma once
#include "d3/v4.h"
#include "d3/vec3_exact.h"

struct D3Track {
    uint32_t head, stream, ranges, stride;
    uint32_t fmt() const { return head >> 28; }
    uint32_t keys() const { return head & 0xFFFFFF; }
    uint32_t key(uint32_t i) const { return stream + ranges + stride * i; }
    template <class M> static D3Track get(uint32_t seq, uint32_t offset)
    {
        D3Track t;
        const uint32_t at = M::r32(seq + 0xC4) + offset;
        t.head = M::r32(at);
        t.stream = at + 4;
        const uint32_t f = t.head >> 28, parts = M::r8(0x0159FAA0 + f * 8 + (t.head >> 24 & 7));
        t.ranges = f == 3 ? parts * 4 : 0;
        t.stride = (f == 3 ? 1 : parts) * M::r32(0x0159FA68 + f * 4);
        return t;
    }
};
struct D3Keys {
    uint32_t i0, i1;
    float alpha;
};

static inline int32_t d3_to_int(float f)        /* fctiwz */
{
    return f >= 2147483648.0f ? 0x7FFFFFFF : f >= -2147483648.0f ? (int32_t)f : INT32_MIN;
}
static inline int32_t d3_min(int32_t a, int32_t b) { return a < b ? a : b; }

/* Keys with a table of their frames. T: 1 or 2 bytes. */
template <class M, int T> static inline uint32_t d3_key_frame(uint32_t table, int32_t i)
{
    return T == 1 ? M::r8(table + (uint32_t)i) : M::r16(table + (uint32_t)i * 2);
}
template <class M, int T>
static inline D3Keys d3_keys_by_table(uint32_t table, int32_t last, int32_t after, int32_t guess, int32_t frame, float at)
{
    int32_t i;
    if ((int32_t)d3_key_frame<M, T>(table, guess) > frame) {
        for (i = guess - 1; i > 0; i--)
            if ((int32_t)d3_key_frame<M, T>(table, i) <= frame) break;
        if (i < 0) i = 0;
    } else {
        for (i = guess + 1; i <= last; i++)
            if ((int32_t)d3_key_frame<M, T>(table, i) > frame) break;
        i = i <= last ? i - 1 : last;
    }
    const int32_t next = i + 1 > last ? after : i + 1;
    const int32_t t0 = (int32_t)d3_key_frame<M, T>(table, i), gap = (int32_t)d3_key_frame<M, T>(table, next) - t0;
    return {(uint32_t)i, (uint32_t)next, (at - (float)t0) / (float)(gap < 1 ? 1 : gap)};
}

/* k: the address of the constants 0 and 1 of the function. */
template <class M> static inline D3Keys d3_find_keys(uint32_t seq, const D3Track& t, uint32_t looping, float rel, uint32_t k)
{
    const float zero = d3_rf<M>(k);
    const int32_t n = (int32_t)t.keys();
    if (n <= 1) return {0, 0, zero};
    if (t.head >> 27 & 1) {
        const int32_t last = n - 1, frames = (int32_t)M::r32(seq + 0x6C);
        const uint32_t table = (t.key((uint32_t)n) + 3) & ~3u;
        const int32_t span = looping ? frames : frames - 1, after = looping ? 0 : last;
        if (!(rel > zero)) return {0, 0, zero};
        if (!(rel < d3_rf<M>(k + 4))) return {(uint32_t)after, (uint32_t)after, zero};
        const float at = rel * (float)span;
        const int32_t at_int = d3_to_int(at), guess_int = d3_to_int(rel * (float)last);
        const int32_t frame = at_int < 0 ? 0 : d3_min(at_int, span - 1), guess = guess_int < 0 ? 0 : d3_min(guess_int, last);
        return frames > 255 ? d3_keys_by_table<M, 2>(table, last, after, guess, frame, at)
                            : d3_keys_by_table<M, 1>(table, last, after, guess, frame, at);
    }
    /* Evenly spread keys: the last answer is kept, for the next track with as many keys. */
    enum : uint32_t { kN = 0x01AD8390, kRel = 0x01AD8394, kLength = 0x01AD8398, kLoop = 0x01AD839C, kI0 = 0x01AD83A0, kI1 = 0x01AD83A4, kAlpha = 0x01AD83A8 };
    const float length = d3_rf<M>(seq + 0x68);
    if (M::r32(kN) == (uint32_t)n && M::r32(kLoop) == looping && length == d3_rf<M>(kLength) && rel == d3_rf<M>(kRel))
        return {M::r32(kI0), M::r32(kI1), d3_rf<M>(kAlpha)};
    M::w32(kN, (uint32_t)n);
    M::w32(kLoop, looping);
    d3_wf<M>(kLength, length);
    d3_wf<M>(kRel, rel);
    D3Keys o = {0, 0, 0};
    if (rel > zero) {
        const bool inside = rel < d3_rf<M>(k + 4);
        const int32_t last = n - 1;
        if (!looping) {
            if (!inside) o = {(uint32_t)last, (uint32_t)last, 0};
            else {
                const float at = rel * (float)last, f = __builtin_floorf(at);
                const int32_t i = d3_min(d3_to_int(f), last);
                o = {(uint32_t)i, (uint32_t)d3_min(i + 1, last), at - f};
            }
        } else if (inside) {
            const int32_t frames = (int32_t)M::r32(seq + 0x6C);
            const float at = rel * (float)frames, f = __builtin_floorf(at);
            const int32_t i = d3_min(d3_to_int(f), frames - 1);
            o = {(uint32_t)i, (uint32_t)(i + 1), at - f};
            if (frames == i + 1) o.i0 = (uint32_t)last, o.i1 = 0;
            else if (frames != n) {
                const float at2 = at / (float)(frames - 1) * (float)last, f2 = __builtin_floorf(at2);
                const int32_t j = d3_min(d3_to_int(f2), last);
                o = {(uint32_t)j, (uint32_t)d3_min(j + 1, last), at2 - f2};
            }
        }
    }
    M::w32(kI0, o.i0);
    M::w32(kI1, o.i1);
    d3_wf<M>(kAlpha, o.alpha);
    return o;
}

/* Rotations */
static inline float d3_bits(uint32_t u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}
template <class M> static inline V4 d3_rotation_at(const D3Track& t, uint32_t p)
{
    enum : uint32_t { K = 0x0021CC20 };     // 0, 1, 32767, 1/32767, 1/1023, 1/511, -1
    const float zero = d3_rf<M>(K);
    float x, y, z;
    switch (t.fmt()) {
    case 2: {
        const float bias = d3_rf<M>(K + 8), scale = d3_rf<M>(K + 12);
        x = y = z = bias;
        if (t.head >> 24 & 1) x = (float)M::r16(p), p += 2;
        if (t.head >> 25 & 1) y = (float)M::r16(p), p += 2;
        if (t.head >> 26 & 1) z = (float)M::r16(p);
        x = (x - bias) * scale, y = (y - bias) * scale, z = (z - bias) * scale;
        const float ww = -d3v::fma1(z, z, d3v::fma1(y, y, d3v::fma1(x, x, -d3_rf<M>(K + 4))));
        return (V4){x, y, z, ww >= 0.0f ? __builtin_sqrtf(ww) : zero};
    }
    case 1:
        x = d3_rf<M>(p), y = d3_rf<M>(p + 4), z = d3_rf<M>(p + 8);
        break;
    case 3: {
        float lo[3] = {zero, zero, zero}, size[3] = {zero, zero, zero};
        uint32_t r = t.stream;
        for (int i = 0; i < 3; i++)
            if (t.head >> (24 + i) & 1) lo[i] = d3_rf<M>(r), size[i] = d3_rf<M>(r + 4), r += 8;
        const uint32_t v = M::r32(p);
        const float c = d3_rf<M>(K + 16);
        x = d3v::fma1((float)((int32_t)(v >> 21) - 1023) * c, size[0], lo[0]);
        y = d3v::fma1((float)((int32_t)(v >> 10 & 0x7FF) - 1023) * c, size[1], lo[1]);
        z = d3v::fma1((float)((int32_t)(v & 0x3FF) - 511) * d3_rf<M>(K + 20), size[2], lo[2]);
        break;
    }
    case 4: {
        const uint32_t v = M::r32(p);
        const float c = d3_rf<M>(K + 16);
        x = (float)((int32_t)(v >> 21) - 1023) * c;
        y = (float)((int32_t)(v >> 10 & 0x7FF) - 1023) * c;
        z = (float)((int32_t)(v & 0x3FF) - 511) * d3_rf<M>(K + 20);
        break;
    }
    case 5: {
        const uint32_t v = M::r32(p);
        x = v >> 21 ? d3_bits((v & 0x80000000u) | ((v >> 28 & 7) + 123) << 23 | (v >> 5 & 0x007F0000u)) : zero;
        y = v >> 10 & 0x7FF ? d3_bits((v << 11 & 0x80000000u) | ((v >> 17 & 7) + 123) << 23 | (v << 6 & 0x007F0000u)) : zero;
        z = v & 0x3FF ? d3_bits((v << 22 & 0x80000000u) | ((v >> 6 & 7) + 123) << 23 | (v << 17 & 0x007E0000u)) : zero;
        break;
    }
    default:
        return (V4){d3_rf<M>(0x01A0C4B0), d3_rf<M>(0x01A0C4B4), d3_rf<M>(0x01A0C4B8), d3_rf<M>(0x01A0C4BC)};
    }
    const float ww = -d3v::fma1(z, z, d3v::fma1(y, y, d3v::fma1(x, x, -d3_rf<M>(K + 4))));
    return (V4){x, y, z, zero - ww >= 0.0f ? zero : __builtin_sqrtf(ww)};
}

/* 0021CC40: a bone's rotation at rel (0 to 1), two keys blended and made a unit quaternion. False, and nothing done: the
 * format is unknown. */
template <class M> static inline bool d3_rotation_key(uint32_t to, uint32_t seq, uint32_t offset, uint32_t looping, float rel)
{
    if (offset == 0xFFFFFFFFu) {
        uint8_t b[16];
        M::rd(0x01A0C4B0, b, 16);
        M::wr(to & ~15u, b, 16);
        return true;
    }
    const D3Track t = D3Track::get<M>(seq, offset);
    if (t.fmt() - 1 > 5) return false;
    const D3Keys k = d3_find_keys<M>(seq, t, looping, rel, 0x0021CC20);
    V4 q = d3_rotation_at<M>(t, t.key(k.i0));
    if (k.i0 != k.i1) {
        const V4 b = d3_rotation_at<M>(t, t.key(k.i1));
        float dot = d3v::fma1(q[0], b[0], q[1] * b[1]);
        dot = d3v::fma1(q[3], b[3], d3v::fma1(q[2], b[2], dot));
        const float one = d3_rf<M>(0x0021CC24), sign = dot >= 0.0f ? one : d3_rf<M>(0x0021CC38);
        q = v4_madd2(v4_splat(one - k.alpha), q, v4_splat(k.alpha * sign) * b);
    }
    const V4 sq = q * q;
    const V4 len = v4_splat((sq[0] + sq[2]) + (sq[1] + sq[3]));
    const V4 half = v4_ld<M>(0x01A11F00), e = v4_rsqrt(len);
    const V4 e2 = v4_madd(e, half - len * half * (e * e), e);
    const V4u fits = (V4u)(len >= v4_ld<M>(0x01A11ED0));
    v4_st<M>(to, v4_sel(v4_ld<M>(0x01A11EC0), v4_fix(e2 * q), fits));
    return true;
}

/* Translations */
template <class M> static inline V4 d3_translation_at(const D3Track& t, uint32_t p)
{
    enum : uint32_t { K = 0x0021DD90 };     // 0, 1, 1/511, 1/1023
    const float zero = d3_rf<M>(K);
    float v[3] = {zero, zero, zero};
    switch (t.fmt()) {
    case 1:
        if (t.head >> 24 & 7) {
            for (int i = 0; i < 3; i++)
                if (t.head >> (24 + i) & 1) v[i] = d3_rf<M>(p), p += 4;
        } else
            for (int i = 0; i < 3; i++) v[i] = d3_rf<M>(p + i * 4);
        break;
    case 2:
        for (int i = 0; i < 3; i++)
            if (t.head >> (24 + i) & 1) v[i] = (float)((int32_t)M::r16(p) - 255), p += 2;
        break;
    case 3: {
        float size[3] = {zero, zero, zero};
        uint32_t r = t.stream;
        for (int i = 0; i < 3; i++)
            if (t.head >> (24 + i) & 1) v[i] = d3_rf<M>(r), size[i] = d3_rf<M>(r + 4), r += 8;
        const uint32_t w = M::r32(p);
        const float c = d3_rf<M>(K + 12);
        v[0] = d3v::fma1((float)((int32_t)(w & 0x3FF) - 511) * d3_rf<M>(K + 8), size[0], v[0]);
        v[1] = d3v::fma1((float)((int32_t)(w >> 10 & 0x7FF) - 1023) * c, size[1], v[1]);
        v[2] = d3v::fma1((float)((int32_t)(w >> 21) - 1023) * c, size[2], v[2]);
        break;
    }
    default:
        for (int i = 0; i < 3; i++) v[i] = d3_rf<M>(0x01A0C494 + i * 4);
    }
    return (V4){v[0], v[1], v[2], 0};
}

/* 0021DDD0: a bone's translation at rel, two keys blended, into the atom's second vector; its scale is kept. */
template <class M> static inline bool d3_translation_key(uint32_t atom, uint32_t seq, uint32_t offset, uint32_t looping, float rel)
{
    const uint32_t to = atom + 16;
    V4 v;
    if (offset == 0xFFFFFFFFu) v = (V4){d3_rf<M>(0x01A0C494), d3_rf<M>(0x01A0C498), d3_rf<M>(0x01A0C49C), 0};
    else {
        const D3Track t = D3Track::get<M>(seq, offset);
        const uint32_t f = t.fmt();
        if (f != 1 && f != 2 && f != 3 && f != 6) return false;
        const D3Keys k = d3_find_keys<M>(seq, t, looping, rel, 0x0021DD90);
        v = d3_translation_at<M>(t, t.key(k.i0));
        if (k.i0 != k.i1) v = v4_madd2(d3_translation_at<M>(t, t.key(k.i1)) - v, v4_splat(k.alpha), v);
    }
    v4_st<M>(to, v4_sel(v, v4_ld<M>(to), (V4u)v4_ld<M>(0x01A57110)));
    return true;
}

/* The tracks of one sequence are read once each, from memory nobody touched this frame. Both loops below first ask for
 * all the headers, and then, a few tracks ahead, for the keys. (Nothing of this in the check: it reads no more than the
 * original.) pairs: {atom, track}. which: 4 rotations, 0 translations. */
template <class M> static inline void d3_fetch_headers(uint32_t pairs, uint32_t count, uint32_t seq, uint32_t which)
{
    if constexpr (!M::overlay) {
        const uint32_t offsets = M::r32(seq + 0xB8), stream = M::r32(seq + 0xC4);
        for (uint32_t i = 0; i < count && i < 256; i++) {
            const uint32_t o = M::r32(offsets + M::r32(pairs + i * 8 + 4) * 8 + which);
            if (o != 0xFFFFFFFFu) __builtin_prefetch(vm_base + (uint32_t)(stream + o));
        }
    }
}
template <class M> static inline void d3_fetch_keys(uint32_t pairs, uint32_t i, uint32_t count, uint32_t seq, uint32_t which, float rel)
{
    if constexpr (!M::overlay) {
        if (i >= count) return;
        const uint32_t o = M::r32(M::r32(seq + 0xB8) + M::r32(pairs + i * 8 + 4) * 8 + which);
        if (o == 0xFFFFFFFFu) return;
        const D3Track t = D3Track::get<M>(seq, o);
        const float n = (float)t.keys();
        const uint32_t k = rel > 0 && rel < 1 ? (uint32_t)(rel * n) : 0;
        __builtin_prefetch(vm_base + t.key(k));
    }
}
