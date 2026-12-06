// The canvas (FCanvas) and the batched elements it fills (FBatchedElements): the tiles of the HUD and the menus.
//
// Canvas: +40 +44 +48 +4C clip origin and size, +50 +54 +58 position, +60 colour (a, r, g, b), +70 the elements.
// Elements: +00 alpha factor, +04 gamma, +18 hit proxy (+10 its number), +1C +20 stack of sort keys, +28 +2C +30 stack
//   of transforms (80 bytes: a matrix, its checksum, 12 bytes nobody sets), +44 +48 +4C the sorted lists (16 bytes: key,
//   items, count, room), +50.. a map from key to list (+50 pairs, +80 +84 +88 hash table), +8C the list last used.
// A list's item: +00 vtable, +04 its batch. Two kinds: batched triangles (016C70B0) and material tiles (016C70E8).
// Triangle batch, 544 bytes: +30 +34 most indices and vertices, +38 mesh elements (80 bytes each, one of them in place,
//   +88 pointer, +8C count, +90 room), +A0 vertices (48 bytes, four in place, +160 pointer, +170 count, +174 room), +190
//   parameters, +194 texture, +198 blend mode, +19C type, +1A0 transform, +1F0 depth field (9 words).
// Mesh element: +0 +4 lowest and highest vertex, +8 indices (six in place, +14 pointer, +18 count, +1C room), +20
//   texture, +24 parameters, +28 blend mode, +2C depth field.
// Tile batch, 112 bytes: +00 material proxy, +10 transform, +60 tiles (36 bytes; +64 count, +68 room).
//
// Every function takes the caller's stack pointer, and works at the depth the original does: the last 12 bytes of a
// transform are what its frame happens to hold, and they are copied around.
#pragma once
#include "cpu/decomp.h"
#include "d3/v4.h"
#include <math.h>
#if (defined(__x86_64__) || defined(_M_X64)) && !defined(V4_PLAIN)
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#define CANVAS_CLMUL 1
#endif

namespace canvas {

enum : uint32_t {
    kCrcTable = 0x019C7CE0,
    kTriangles = 0x016C70B0, kTiles = 0x016C70E8,      // vtables of the two kinds of item
    kThis = 0x00018EF0, kNull = 0x000C4800,            // "return this", "return 0"
    kWidth = 0x0108A9EC, kHeight = 0x0108AA10,         // a 2D texture's size
};

inline float fma1(float a, float c, float b) { return (float)__builtin_fma((double)a, (double)c, (double)b); }
// fnmsubs: -(a*c - b); a NaN keeps its sign
inline float nmsub1(float a, float c, float b) { const float r = fma1(a, c, -b); return r != r ? r : -r; }

// ---- the checksum (appMemCrc): CRC-32 with the top bit first, over guest bytes -----------------------------------

struct CrcTables {
    uint32_t t[4][256];
    constexpr CrcTables() : t()
    {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t x = i << 24;
            for (int k = 0; k < 8; k++) x = x & 0x80000000u ? (x << 1) ^ 0x04C11DB7u : x << 1;
            t[0][i] = x;
        }
        for (uint32_t i = 0; i < 256; i++)
            for (int k = 1; k < 4; k++) t[k][i] = (t[k - 1][i] << 8) ^ t[0][t[k - 1][i] >> 24];
    }
};
inline constexpr CrcTables kCrc{};

inline uint32_t crc_bytes(uint32_t x, const uint8_t* p, uint32_t n)     // four bytes a step
{
    for (; n >= 4; n -= 4, p += 4) {
        uint32_t w;
        memcpy(&w, p, 4);
        x ^= __builtin_bswap32(w);
        x = kCrc.t[3][x >> 24] ^ kCrc.t[2][x >> 16 & 255] ^ kCrc.t[1][x >> 8 & 255] ^ kCrc.t[0][x & 255];
    }
    for (; n; n--, p++) x = kCrc.t[0][(x >> 24) ^ *p] ^ (x << 8);
    return x;
}

#ifdef CANVAS_CLMUL
// x^n mod P, and the numbers the last step needs
constexpr uint32_t crc_xn(uint32_t n)
{
    uint32_t x = 1;
    for (uint32_t i = 0; i < n; i++) x = x & 0x80000000u ? (x << 1) ^ 0x04C11DB7u : x << 1;
    return x;
}
constexpr uint64_t crc_quotient()      // floor(x^64 / P), 33 bits
{
    uint64_t q = 0, r = 1;             // r: what is left of x^k
    for (int k = 0; k < 64; k++) {
        r <<= 1;
        q <<= 1;
        if (r >> 32) {
            r ^= 0x104C11DB7ull;
            q |= 1;
        }
    }
    return q;
}
// 64 bytes, as four lots of 16 (first byte first) multiplied together without carries
__attribute__((target("pclmul,sse4.1"))) inline uint32_t crc_64(uint32_t x, const uint8_t* p)
{
    const __m128i rev = _mm_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    const __m128i k = _mm_set_epi64x((long long)crc_xn(192), (long long)crc_xn(128));
    __m128i v = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)p), rev);
    v = _mm_xor_si128(v, _mm_set_epi32((int)x, 0, 0, 0));
    for (int i = 16; i < 64; i += 16) {
        const __m128i d = _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(p + i)), rev);
        v = _mm_xor_si128(_mm_xor_si128(_mm_clmulepi64_si128(v, k, 0x11), _mm_clmulepi64_si128(v, k, 0x00)), d);
    }
    // 128 bits to 96 to 64 (times x^32), then one Barrett step
    const __m128i k2 = _mm_set_epi64x((long long)crc_xn(64), (long long)crc_xn(96));
    __m128i w = _mm_xor_si128(_mm_clmulepi64_si128(v, k2, 0x01), _mm_slli_si128(_mm_move_epi64(v), 4));
    const __m128i hi = _mm_srli_si128(w, 8);                              // bits 64..95 of it
    w = _mm_xor_si128(_mm_clmulepi64_si128(hi, k2, 0x10), _mm_move_epi64(w));
    const __m128i b = _mm_set_epi64x((long long)crc_quotient(), 0x104C11DB7ll);
    __m128i q = _mm_clmulepi64_si128(_mm_srli_epi64(w, 32), b, 0x10);
    q = _mm_clmulepi64_si128(_mm_srli_epi64(q, 32), b, 0x00);
    return (uint32_t)_mm_cvtsi128_si32(_mm_xor_si128(w, q));
}
inline bool has_clmul()
{
    static const bool yes = [] {
#ifdef _MSC_VER
        int r[4];
        __cpuid(r, 1);
        return (r[2] >> 1 & 1) && (r[2] >> 19 & 1);
#else
        unsigned a, b, c, d;
        return __get_cpuid(1, &a, &b, &c, &d) && (c >> 1 & 1) && (c >> 19 & 1);
#endif
    }();
    return yes;
}
#endif

// The checksum of n bytes the host has (guest order), as 00010CF8 gives it.
template <class M> inline uint32_t crc(const uint8_t* p, uint32_t n, uint32_t start)
{
    if constexpr (M::overlay) {        // the check: the guest's table may have been changed on purpose
        uint32_t x = ~start;
        bool usual = true;
        for (uint32_t i = 0; i < n; i++) {
            const uint32_t k = (x >> 24) ^ p[i], v = M::r32(kCrcTable + 4 * k);
            usual = usual && v == kCrc.t[0][k];
            x = v ^ (x << 8);
        }
        if (!usual) return ~x;
    }
#ifdef CANVAS_CLMUL
    if (n == 64 && has_clmul()) return ~crc_64(~start, p);
#endif
    return ~crc_bytes(~start, p, n);
}

// ---- arrays ------------------------------------------------------------------------------------------------------

// How much room an array of `num` gets (00010390).
inline int32_t slack(int32_t num, int32_t max, int32_t size)
{
    if (num < max) {
        const uint32_t d = (uint32_t)max - (uint32_t)num, bytes = d * (uint32_t)size;
        const bool big = bytes >= 0x4000;
        const bool much = big || (int32_t)(3u * (uint32_t)num) < (int32_t)(2u * (uint32_t)max);
        if (much && (d > 0x40 || num == 0)) return num;
        return max;
    }
    if (num <= 0) return 0;
    if (max == 0 && num <= 4) return 4;
    if (max == 0 && num <= 6) return 6;
    const int32_t r = (int32_t)((uint32_t)num + (uint32_t)((int32_t)(3u * (uint32_t)num) / 8) + 16u);
    return num <= r ? r : 0x7FFFFFFF;
}

template <class M> inline uint32_t app_realloc(ppu_context* ctx, uint32_t sp, uint32_t p, uint32_t bytes)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
    ctx->gpr[4] = bytes;
    ctx->gpr[5] = 8;
    D3_CALL(M, ctx, 0001028C);
    return (uint32_t)ctx->gpr[3];
}
template <class M> inline uint32_t app_malloc(ppu_context* ctx, uint32_t sp, uint32_t bytes)
{
    ctx->gpr[1] = sp;
    ctx->gpr[3] = bytes;
    ctx->gpr[4] = 8;
    D3_CALL(M, ctx, 000107DC);
    return (uint32_t)ctx->gpr[3];
}

// One more element in an array whose pointer, count and room are at a, a + 4, a + 8; its address.
template <class M> inline uint32_t array_add(ppu_context* ctx, uint32_t sp, uint32_t a, uint32_t size)
{
    const uint32_t n = M::r32(a + 4);
    const int32_t max = (int32_t)M::r32(a + 8), nn = (int32_t)(n + 1);
    M::w32(a + 4, (uint32_t)nn);
    if (nn > max) {
        const uint32_t room = (uint32_t)slack(nn, max, (int32_t)size), p = M::r32(a);
        M::w32(a + 8, room);
        if (p | room) M::w32(a, app_realloc<M>(ctx, sp, p, room * size));
    }
    return M::r32(a) + n * size;
}

// ---- transforms --------------------------------------------------------------------------------------------------

// a * b, as the engine's own vector code does it: a row is x*b0, then + y*b1, + z*b2, + w*b3, each one rounding.
inline void mul44(V4* r, const V4* a, const V4* b)
{
    for (int i = 0; i < 4; i++)
        r[i] = v4_madd(V4_SPLAT(a[i], 3), b[3], v4_madd(V4_SPLAT(a[i], 2), b[2], v4_madd(V4_SPLAT(a[i], 1), b[1], V4_SPLAT(a[i], 0) * b[0])));
}

// 0063E0CC: matrix m times the top of the stack, on top of it.
template <class M> inline void push_transform(ppu_context* ctx, uint32_t sp, uint32_t el, const V4* m)
{
    const uint32_t f = sp - 0xD0, top = M::r32(el + 0x28) + (M::r32(el + 0x2C) - 1) * 80;
    const V4 p[4] = { v4_ld<M>(top), v4_ld<M>(top + 16), v4_ld<M>(top + 32), v4_ld<M>(top + 48) };
    V4 r[4];
    mul44(r, m, p);
    V4b out[5];
    for (int i = 0; i < 4; i++) out[i] = v4_swap((V4b)v4_fix(r[i]));
    const uint32_t sum = __builtin_bswap32(crc<M>((const uint8_t*)out, 64, 0));
    M::rd(f + 0xB0, &out[4], 16);              // 12 bytes nobody sets
    memcpy(&out[4], &sum, 4);
    const uint32_t at = array_add<M>(ctx, f, el + 0x28, 80);
    if (!at) return;
    const uint32_t d = at & ~15u;
    M::wr(d, out, 80);
}

// 0063DE2C: the top taken off.
template <class M> inline void pop_transform(ppu_context* ctx, uint32_t sp, uint32_t el)
{
    const int32_t n = (int32_t)(M::r32(el + 0x2C) - 1), max = (int32_t)M::r32(el + 0x30);
    M::w32(el + 0x2C, (uint32_t)n);
    const int32_t room = slack(n, max, 80);
    if (room == max) return;
    const uint32_t p = M::r32(el + 0x28);
    M::w32(el + 0x30, (uint32_t)room);
    if (p | (uint32_t)room) M::w32(el + 0x28, app_realloc<M>(ctx, sp - 0x80, p, (uint32_t)room * 80));
}

// The rotation matrix of a rotator, rows 0 to 2.
template <class M> inline float trig(uint32_t angle) { return d3_rf<M>(0x019AD65C + (angle & 0xFFFC)); }
template <class M> inline void rotation(uint32_t pitch, uint32_t yaw, uint32_t roll, V4* row)
{
    const float sr = trig<M>(roll), sp = trig<M>(pitch), sy = trig<M>(yaw), cr = trig<M>(roll + 0x4000), cp = trig<M>(pitch + 0x4000),
                cy = trig<M>(yaw + 0x4000);
    const float crsp = cr * sp, spsr = sp * sr;
    const auto f = [](float a, float c, float b) { return __builtin_fmaf(a, c, b); };
    row[0] = (V4){ cp * cy, cp * sy, sp, 0.0f };
    row[1] = (V4){ f(spsr, cy, -(cr * sy)), f(spsr, sy, cr * cy), -(cp * sr), 0.0f };
    row[2] = (V4){ -f(crsp, cy, sr * sy), f(cy, sr, -(crsp * sy)), cp * cr, 0.0f };
}

// Rotation about the point (ax, ay): a move by -(ax, ay), the rotation, a move by (ax, ay). `one` and `rows` are the
// places of the function's own 1 and rows of a unit matrix.
template <class M> inline void about_point(V4* r, float ax, float ay, uint32_t pitch, uint32_t yaw, uint32_t roll, uint32_t one, uint32_t rows)
{
    const float o = d3_rf<M>(one);
    V4 rot[4], a[4], t[4];
    rotation<M>(pitch, yaw, roll, rot);
    rot[3] = (V4){ d3_rf<M>(0x01A0C494), d3_rf<M>(0x01A0C498), d3_rf<M>(0x01A0C49C), o };
    a[0] = (V4){ o, 0.0f, 0.0f, 0.0f };
    a[1] = (V4){ 0.0f, o, 0.0f, 0.0f };
    a[2] = (V4){ 0.0f, 0.0f, o, 0.0f };
    a[3] = (V4){ -ax, -ay, -0.0f, o };
    mul44(t, a, rot);
    const V4 b[4] = { v4_ld<M>(rows), v4_ld<M>(rows + 16), v4_ld<M>(rows + 32),
                      V4_SHUF(((V4){ ax, ay, 0.0f, 0.0f }), v4_ld<M>(rows + 48), 0, 1, 6, 7) };
    mul44(r, t, b);
}

// ---- batches -----------------------------------------------------------------------------------------------------

// 005F8DE4: the list of this sort key.
template <class M> inline uint32_t sorted_list(ppu_context* ctx, uint32_t sp, uint32_t el, uint32_t key)
{
    const int32_t last = (int32_t)M::r32(el + 0x8C), n = (int32_t)M::r32(el + 0x48);
    const uint32_t data = M::r32(el + 0x44);
    if (last >= 0 && last < n) {
        const uint32_t e = data + (uint32_t)last * 16;
        if (M::r32(e) == key) return e;
    }
    const uint32_t size = M::r32(el + 0x88);
    if (size) {
        const uint32_t far_table = M::r32(el + 0x84), pairs = M::r32(el + 0x50);
        uint32_t i = M::r32((far_table ? far_table : el + 0x80) + (key & (size - 1)) * 4);
        while (i != 0xFFFFFFFFu && M::r32(pairs + i * 16) != key) i = M::r32(pairs + i * 16 + 8);
        if (i != 0xFFFFFFFFu && pairs + i * 16) {
            const uint32_t k = M::r32(pairs + i * 16 + 4);
            M::w32(el + 0x8C, k);
            return data + k * 16;
        }
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = el;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)key;
    D3_CALL(M, ctx, 005F8DE4);
    return (uint32_t)ctx->gpr[3];
}
template <class M> inline uint32_t sorted_list_now(ppu_context* ctx, uint32_t sp, uint32_t el)
{
    return sorted_list<M>(ctx, sp, el, M::r32(M::r32(el + 0x1C) + (M::r32(el + 0x20) - 1) * 4));
}

// The last item of a list if it is of the kind that answers in this vtable slot, else 0.
template <class M> inline uint32_t last_item(ppu_context* ctx, uint32_t sp, uint32_t list, uint32_t slot)
{
    const int32_t n = (int32_t)M::r32(list + 8);
    if (n <= 0) return 0;
    const uint32_t item = M::r32(M::r32(list + 4) + ((uint32_t)n - 1) * 4), code = M::r32(M::r32(M::r32(item) + slot));
    if (code == kThis) return item;
    if (code == kNull) return 0;
    ctx->gpr[1] = sp;
    ctx->gpr[3] = item;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}

// A transform (80 bytes) copied, by aligned lots of 16.
template <class M> inline void copy_transform(uint32_t d, uint32_t s)
{
    V4b b[5];
    M::rd(s & ~15u, b, 80);
    M::wr(d & ~15u, b, 80);
}

// The depth field words of a call: all zero (what the canvas passes), or from memory.
struct DepthField {
    uint32_t ea;                               // 0: zeros
    template <class M> uint32_t word(int i) const { return ea ? M::r32(ea + 4 * (uint32_t)i) : 0; }
    template <class M> bool same(uint32_t at) const
    {
        const uint32_t on = word<M>(0) >> 31, its = M::r32(at) >> 31;
        if (on != its) return false;
        if (!its) return true;
        for (int i = 1; i < 9; i++) {
            const uint32_t w = word<M>(i);
            float f;
            memcpy(&f, &w, 4);
            if (!(f == d3_rf<M>(at + 4 * (uint32_t)i))) return false;
        }
        return true;
    }
    template <class M> void store(uint32_t at) const
    {
        for (int i = 0; i < 9; i++) M::w32(at + 4 * (uint32_t)i, word<M>(i));
    }
};

// 005F8FC4: the triangle batch to add to: the last one if it is alike, else a new one.
template <class M> inline uint32_t triangle_batch(ppu_context* ctx, uint32_t sp, uint32_t el, uint32_t type, uint32_t params, uint32_t tex,
                                                  uint32_t blend, DepthField df)
{
    const uint32_t f = sp - 0xC0, list = sorted_list_now<M>(ctx, f, el);
    const uint32_t top = M::r32(el + 0x28) + M::r32(el + 0x2C) * 80;
    const uint32_t item = last_item<M>(ctx, f, list, 0xC);
    if (item) {
        const uint32_t b = M::r32(item + 4);
        if (M::r32(b + 0x190) == params && M::r32(b + 0x194) == tex && M::r32(b + 0x198) == blend && M::r32(b + 0x19C) == type &&
            M::r32(b + 0x1E0) == M::r32(top - 0x10) && df.same<M>(b + 0x1F0))
            return M::r32(item + 4);
    }
    const uint32_t fresh = app_malloc<M>(ctx, f, 8);
    if (fresh) {
        M::w32(fresh, kTriangles);
        const uint32_t b = app_malloc<M>(ctx, f, 544);
        if (b) {
            for (uint32_t o = 0; o < 0x30; o += 4) M::w32(b + o, 0);
            M::w32(b + 0x30, M::r32(0x01991268) >> 2);
            const uint32_t most = M::r32(0x01991264) / 48;
            M::w32(b + 0x34, most < 0xFFFF ? most : 0xFFFF);
            static const uint16_t kZero[] = { 0x88, 0x8C, 0x90, 0x160, 0x170, 0x174, 0x180, 0x184, 0x188 };
            for (int i = 0; i < 9; i++) M::w32(b + kZero[i], 0);
            M::w32(b + 0x190, params);
            if (params) M::w32(params + 4, M::r32(params + 4) + 1);
            M::w32(b + 0x194, tex);
            M::w32(b + 0x198, blend);
            M::w32(b + 0x19C, type);
            copy_transform<M>(b + 0x1A0, top - 80);
            df.store<M>(b + 0x1F0);
        }
        M::w32(fresh + 4, b);
    }
    const uint32_t at = array_add<M>(ctx, f, list + 4, 4);
    if (at) M::w32(at, fresh);
    return M::r32(fresh + 4);
}

// 012110A4: room for one more vertex; its address.
template <class M> inline uint32_t add_vertex(ppu_context* ctx, uint32_t sp, uint32_t a)
{
    const uint32_t f = sp - 0x90, n = M::r32(a + 0xD0);
    const int32_t max = (int32_t)M::r32(a + 0xD4), nn = (int32_t)(n + 1);
    M::w32(a + 0xD0, (uint32_t)nn);
    if (nn > max) {
        const uint32_t room = (uint32_t)nn <= 4 ? 4u : (uint32_t)slack(nn, max, 48), p = M::r32(a + 0xC0);
        M::w32(a + 0xD4, room);
        if (room <= 4) {
            if (p) {
                M::move(a, p, n * 48);
                M::w32(a + 0xC0, app_realloc<M>(ctx, f, p, 0));
            }
        } else {
            const uint32_t q = app_realloc<M>(ctx, f, p, room * 48);
            M::w32(a + 0xC0, q);
            if (!p) M::move(q, a, n * 48);
        }
    }
    const uint32_t p = M::r32(a + 0xC0);
    return (p ? p : a) + n * 48;
}

// One index of a mesh element (005F987C's three).
template <class M> inline void add_index(ppu_context* ctx, uint32_t f, uint32_t e, uint32_t vertex)
{
    const uint32_t n = M::r32(e + 0x18), low = M::r32(e);
    const int32_t max = (int32_t)M::r32(e + 0x1C), nn = (int32_t)(n + 1);
    M::w32(e + 0x18, (uint32_t)nn);
    if (nn > max) {
        const uint32_t room = (uint32_t)nn <= 6 ? 6u : (uint32_t)slack(nn, max, 2), p = M::r32(e + 0x14);
        M::w32(e + 0x1C, room);
        if (room <= 6) {
            if (p) {
                M::move(e + 8, p, n * 2);
                M::w32(e + 0x14, app_realloc<M>(ctx, f, p, 0));
            }
        } else {
            const uint32_t q = app_realloc<M>(ctx, f, p, room * 2);
            M::w32(e + 0x14, q);
            if (!p) M::move(q, e + 8, n * 2);
        }
    }
    const uint32_t p = M::r32(e + 0x14), at = (p ? p : e + 8) + n * 2;
    if (at) M::w16(at, (uint16_t)(vertex - low));
}

// 005F987C: a triangle of three vertices of batch b, in the mesh element that fits, or a new one.
template <class M> inline void add_triangle(ppu_context* ctx, uint32_t sp, uint32_t b, int32_t i0, int32_t i1, int32_t i2, uint32_t params,
                                            uint32_t tex, uint32_t blend, DepthField df)
{
    const uint32_t f = sp - 0xE0, arr = b + 0x38, heap = M::r32(b + 0x88), data = heap ? heap : arr;
    const int32_t n = (int32_t)M::r32(b + 0x8C), max_i = (int32_t)M::r32(b + 0x30), max_v = (int32_t)M::r32(b + 0x34);
    uint32_t e = 0;
    for (int32_t k = 0; k < n; k++) {
        const uint32_t q = data + (uint32_t)k * 80;
        if (M::r32(q + 0x20) != tex || M::r32(q + 0x24) != params || M::r32(q + 0x28) != blend) continue;
        if ((int32_t)(M::r32(q + 0x18) + 3) >= max_i || !df.same<M>(q + 0x2C)) continue;
        const uint32_t low = M::r32(q);
        const int32_t d0 = (int32_t)((uint32_t)i0 - low), d1 = (int32_t)((uint32_t)i1 - low), d2 = (int32_t)((uint32_t)i2 - low);
        if (d0 < 0 || d0 >= max_v || d1 < 0 || d1 >= max_v || d2 < 0 || d2 >= max_v) continue;
        e = q;
        break;
    }
    if (!e) {
        const auto apart = [](int32_t x, int32_t y) { const int32_t d = (int32_t)((uint32_t)x - (uint32_t)y); return d >= 0 ? d : (int32_t)(0u - (uint32_t)d); };
        if (apart(i0, i1) >= max_v || apart(i0, i2) >= max_v) return;
        const uint32_t nn = (uint32_t)n + 1;
        const int32_t max = (int32_t)M::r32(arr + 0x58);
        if ((int32_t)nn > max && !(nn <= 1 && !heap)) {
            ctx->gpr[1] = f;
            ctx->gpr[3] = 80;
            ctx->gpr[4] = arr;
            D3_CALL(M, ctx, 01210F34);
            e = (uint32_t)ctx->gpr[3];
        } else {
            M::w32(arr + 0x54, nn);
            if ((int32_t)nn > max) M::w32(arr + 0x58, 1);
            e = data + (uint32_t)n * 80;
        }
        if (e) {
            M::w32(e + 0x14, 0);
            M::w32(e + 0x18, 0);
            M::w32(e + 0x1C, 0);
        }
        M::w32(e + 0x20, tex);
        M::w32(e + 0x24, params);
        if (params) M::w32(params + 4, M::r32(params + 4) + 1);
        M::w32(e + 0x28, blend);
        df.store<M>(e + 0x2C);
        M::w32(e + 4, (uint32_t)i0);
        int32_t low = i1;
        if (!(i0 > low)) low = i0;
        M::w32(e, (uint32_t)(low > i2 ? i2 : low));
        if (!e) return;
    }
    // three indices
    const uint32_t have = M::r32(e + 0x18), far_index = M::r32(e + 0x14);
    const int32_t room = (int32_t)M::r32(e + 0x1C), want = (int32_t)(have + 3);
    if (want <= room || (!far_index && have <= 3)) {
        const uint32_t low = M::r32(e), at = (far_index ? far_index : e + 8) + have * 2;
        M::w32(e + 0x18, (uint32_t)want);
        if (want > room) M::w32(e + 0x1C, 6);
        M::w16(at, (uint16_t)((uint32_t)i0 - low));
        M::w16(at + 2, (uint16_t)((uint32_t)i1 - low));
        M::w16(at + 4, (uint16_t)((uint32_t)i2 - low));
    } else {
        add_index<M>(ctx, f, e, (uint32_t)i0);
        add_index<M>(ctx, f, e, (uint32_t)i1);
        add_index<M>(ctx, f, e, (uint32_t)i2);
    }
    int32_t high = (int32_t)M::r32(e + 4);
    if (!(high > i0)) high = i0;
    if (high < i1) high = i1;
    if (high < i2) high = i2;
    M::w32(e + 4, (uint32_t)high);
}

// ---- tiles -------------------------------------------------------------------------------------------------------

struct Colour { float r, g, b, a; };

struct Quad { float x, y, w, sx, sy, u, v, su, sv; };

// A vertex: position, texture place, colour, hit proxy.
template <class M> inline void put_vertex(uint32_t at, float x, float y, float w, float u, float v, const Colour& c, uint32_t hit)
{
    if (!at) return;
    const V4 a = { x, y, 0.0f, w }, b = { u, v, c.r, c.g };
    const V4b k[2] = { v4_swap((V4b)a), v4_swap((V4b)b) };
    M::wr(at, k, 32);
    uint32_t t[3];
    memcpy(t, &c.b, 8);
    t[2] = hit;
    for (uint32_t& i : t) i = __builtin_bswap32(i);
    M::wr(at + 32, t, 12);
}

// 005FA510: a rectangle, two triangles of a batch.
template <class M> inline void add_quad(ppu_context* ctx, uint32_t sp, uint32_t el, const Quad& q, const Colour& in, uint32_t tex, uint32_t blend)
{
    const uint32_t f = sp - 0x170;
    const float one = d3_rf<M>(0x0008C3F0), bright = d3_rf<M>(0x0199B944);
    const auto lit = [&](float c) {
        const float t = c * bright, s = (double)one - (double)bright >= 0.0 ? c : t;
        return (double)bright - (double)one >= 0.0 ? s : t;
    };
    const Colour c = { lit(in.r), lit(in.g), lit(in.b), in.a * d3_rf<M>(el) };
    if (!tex) tex = M::r32(0x01A1CBD0);
    const DepthField none = { 0 };
    const uint32_t b = triangle_batch<M>(ctx, f, el, 1, 0, tex, blend, none), va = b + 0xA0;
    const int32_t first = (int32_t)M::r32(b + 0x170);
    const uint32_t proxy = M::r32(el + 0x18), hit = (proxy ? M::r32(proxy + 0x10) : 0xFFFFFFFFu) & 0xFFFFFF;
    const float x0 = q.x * q.w, y0 = q.y * q.w, x1 = (q.sx + q.x) * q.w, y1 = (q.sy + q.y) * q.w;
    int32_t i[4] = { first, first + 1, first + 2, first + 3 };
    uint32_t at[4];
    const int32_t room = (int32_t)M::r32(b + 0x174);
    const uint32_t p = M::r32(b + 0x160);
    if (first >= 0 && ((int32_t)((uint32_t)first + 4) <= room || (first == 0 && !p))) {
        const uint32_t base = (p ? p : va) + (uint32_t)first * 48;
        if (room < first + 4) M::w32(b + 0x174, 4);
        M::w32(b + 0x170, (uint32_t)first + 4);
        for (uint32_t k = 0; k < 4; k++) at[k] = base + k * 48;
        put_vertex<M>(at[0], x0, y0, q.w, q.u, q.v, c, hit);
        put_vertex<M>(at[1], x1, y0, q.w, q.su + q.u, q.v, c, hit);
        put_vertex<M>(at[2], x0, y1, q.w, q.u, q.sv + q.v, c, hit);
        put_vertex<M>(at[3], x1, y1, q.w, q.su + q.u, q.sv + q.v, c, hit);
    } else {
        put_vertex<M>(add_vertex<M>(ctx, f, va), x0, y0, q.w, q.u, q.v, c, hit);
        i[1] = (int32_t)M::r32(b + 0x170);
        put_vertex<M>(add_vertex<M>(ctx, f, va), x1, y0, q.w, q.su + q.u, q.v, c, hit);
        i[2] = (int32_t)M::r32(b + 0x170);
        put_vertex<M>(add_vertex<M>(ctx, f, va), x0, y1, q.w, q.u, q.sv + q.v, c, hit);
        i[3] = (int32_t)M::r32(b + 0x170);
        put_vertex<M>(add_vertex<M>(ctx, f, va), x1, y1, q.w, q.su + q.u, q.sv + q.v, c, hit);
    }
    add_triangle<M>(ctx, f, b, i[0], i[1], i[3], 0, tex, blend, none);
    add_triangle<M>(ctx, f, b, i[0], i[3], i[2], 0, tex, blend, none);
}

// A texture's width or height (slots 12C and 130).
template <class M> inline float texture_size(ppu_context* ctx, uint32_t sp, uint32_t tex, uint32_t slot)
{
    const uint32_t code = M::r32(M::r32(M::r32(tex) + slot));
    if (code == kWidth) return (float)(int32_t)M::r32(tex + 0x12C);
    if (code == kHeight) return (float)(int32_t)M::r32(tex + 0x130);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = tex;
    d3_icall<M>(ctx, code);
    return (float)ctx->fpr[1];
}

// 0063DEB8: a tile of a texture (places in texels), cut at the clip rectangle's right and bottom. The colour comes from
// `col`, or from guest memory at `col_ea`.
template <class M> inline void texture_tile(ppu_context* ctx, uint32_t sp, uint32_t cv, uint32_t tex, float x, float y, float w, float sx, float sy,
                                            float u, float v, float su, float sv, const Colour* col, uint32_t col_ea, uint32_t blend)
{
    const uint32_t f = sp - 0x120;
    if (!M::r32(cv + 0x70) || !tex) return;
    const float right = d3_rf<M>(cv + 0x40) + d3_rf<M>(cv + 0x48), low = d3_rf<M>(cv + 0x44) + d3_rf<M>(cv + 0x4C), zero = d3_rf<M>(0x0008B6F0);
    const float ex = x + sx, ey = y + sy;
    const float cx = (double)right - (double)ex >= 0.0 ? sx : right - x, cy = (double)low - (double)ey >= 0.0 ? sy : low - y;
    if (sx <= zero || !(sy > zero)) return;
    const float tw = texture_size<M>(ctx, f, tex, 0x12C), th = texture_size<M>(ctx, f, tex, 0x130);
    const uint32_t el = M::r32(cv + 0x70), res = M::r32(tex + 0xA8);
    Quad q = { x, y, w, cx, cy, u / tw, v / th, 0.0f, 0.0f };
    q.su = (su / tw) * cx / sx;
    q.sv = (sv / th) * cy / sy;
    const uint32_t mode = blend <= 5 ? blend : 2;
    const Colour c = col ? *col : Colour{ d3_rf<M>(col_ea), d3_rf<M>(col_ea + 4), d3_rf<M>(col_ea + 8), d3_rf<M>(col_ea + 12) };
    add_quad<M>(ctx, f, el, q, c, res, mode);
}

// 0063E410: a tile of a texture turned about a point of it (ax, ay: shares of its size).
template <class M> inline void turned_tile(ppu_context* ctx, uint32_t sp, uint32_t cv, uint32_t tex, uint32_t pitch, uint32_t yaw, uint32_t roll,
                                           float sx, float sy, float u, float v, float su, float sv, float ax, float ay)
{
    if (!tex) return;
    const uint32_t f = sp - 0x230;
    const float px = d3_rf<M>(cv + 0x40) + d3_rf<M>(cv + 0x50), py = d3_rf<M>(cv + 0x44) + d3_rf<M>(cv + 0x54);
    V4 m[4], t[4], a[4];
    const float one = d3_rf<M>(0x0063E384);
    about_point<M>(m, ax * sx, ay * sy, pitch, yaw, roll, 0x0063E384, 0x0063E3C0);
    a[0] = (V4){ one, 0.0f, 0.0f, 0.0f };
    a[1] = (V4){ 0.0f, one, 0.0f, 0.0f };
    a[2] = (V4){ 0.0f, 0.0f, one, 0.0f };
    a[3] = (V4){ -px, -py, -0.0f, one };
    mul44(t, a, m);
    const V4 b[4] = { v4_ld<M>(0x0063E3C0), v4_ld<M>(0x0063E3D0), v4_ld<M>(0x0063E3E0),
                      V4_SHUF(((V4){ px, py, 0.0f, 0.0f }), v4_ld<M>(0x0063E3F0), 0, 1, 6, 7) };
    mul44(m, t, b);
    push_transform<M>(ctx, f, M::r32(cv + 0x70), m);
    const float w = d3_rf<M>(cv + 0x58);
    const uint32_t k = M::r32(cv + 0x60);
    const Colour c = { d3_rf<M>(0x019907D4 + (k >> 16 & 255) * 4), d3_rf<M>(0x019907D4 + (k >> 8 & 255) * 4), d3_rf<M>(0x019907D4 + (k & 255) * 4),
                       (float)(k >> 24) * d3_rf<M>(0x001027B8) };
    texture_tile<M>(ctx, f, cv, tex, px, py, w, sx, sy, u, v, su, sv, &c, 0, 2);
    pop_transform<M>(ctx, f, M::r32(cv + 0x70));
}

// ---- material tiles ----------------------------------------------------------------------------------------------

// 005FA958: a tile of a material.
template <class M> inline void add_material_tile(ppu_context* ctx, uint32_t sp, uint32_t el, uint32_t proxy, uint32_t hit, uint32_t freeze,
                                                 const float (&t)[8])
{
    const uint32_t f = sp - 0x100, list = sorted_list_now<M>(ctx, f, el);
    const uint32_t top = M::r32(el + 0x28) + M::r32(el + 0x2C) * 80;
    uint32_t item = last_item<M>(ctx, f, list, 0x10);
    if (item) {
        const uint32_t b = M::r32(item + 4);
        if (M::r32(b) != proxy || M::r32(b + 0x50) != M::r32(top - 0x10)) item = 0;
    }
    if (!item) {
        item = app_malloc<M>(ctx, f, 16);
        if (item) {
            const uint32_t gamma = M::r32(el + 4);
            M::w32(item, kTiles);
            const uint32_t b = app_malloc<M>(ctx, f, 112);
            if (b) {
                M::w32(b, proxy);
                copy_transform<M>(b + 0x10, top - 80);
                M::w32(b + 0x60, 0);
                M::w32(b + 0x64, 0);
                M::w32(b + 0x68, 0);
            }
            M::w32(item + 4, b);
            M::w32(item + 8, freeze);
            M::w32(item + 12, gamma);
        }
        const uint32_t at = array_add<M>(ctx, f, list + 4, 4);
        if (at) M::w32(at, item);
    }
    const uint32_t at = array_add<M>(ctx, f, M::r32(item + 4) + 0x60, 36);
    if (!at) return;
    uint32_t w[9];
    memcpy(w, t, 32);
    w[8] = hit;
    for (uint32_t& i : w) i = __builtin_bswap32(i);
    M::wr(at, w, 36);
}

// FName(L"fDisplayBrightness", FNAME_Add): the number in the table of names.
inline constexpr char kBrightness[] = "fDisplayBrightness";
inline constexpr uint32_t kBrightnessText = 0x015E336C;
constexpr uint32_t brightness_hash()
{
    uint32_t h = 0;
    for (const char* p = kBrightness; *p; p++) h = (h >> 8) ^ kCrc.t[0][(h ^ (uint8_t)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p)) & 255];
    return h;
}
template <class M> inline uint64_t brightness_name(ppu_context* ctx, uint32_t sp, uint32_t out)
{
    bool usual = true;
    if constexpr (M::overlay) {
        uint32_t h = 0;
        for (const char* p = kBrightness; *p; p++) {
            const uint32_t k = (h ^ (uint8_t)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p)) & 255;
            usual = usual && M::r32(kCrcTable + 4 * k) == kCrc.t[0][k];
            h = (h >> 8) ^ kCrc.t[0][k];
        }
    }
    if (usual && M::r32(0x01990CB8)) {
        constexpr uint32_t h = brightness_hash();
        for (uint32_t e = M::r32(0x019C81F4 + (h & 0xFFF) * 4); e; e = M::r32(e + 4)) {
            const uint32_t id = M::r32(e);
            if (id & 1) continue;
            uint32_t i = 0;
            for (; ; i++) {
                const uint8_t a = M::r8(e + 8 + i), b = (uint8_t)kBrightness[i];
                if (!a && !b) return (uint64_t)(uint32_t)((int32_t)id >> 1) << 32;
                if (a != b && M::r8(0x0199E958 + a) != M::r8(0x0199E958 + b)) break;
            }
        }
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = out;
    ctx->gpr[4] = kBrightnessText;
    ctx->gpr[5] = 1;
    ctx->gpr[6] = 1;
    D3_CALL(M, ctx, 00018120);
    return M::r64(out);
}

// 0063E9F8: a tile of a material; the material gets the display's brightness if it asks for it.
template <class M> inline void material_tile(ppu_context* ctx, uint32_t sp, uint32_t cv, uint32_t mat, float x, float y, float sx, float sy, float u,
                                             float v, float su, float sv)
{
    const uint32_t f = sp - 0x120;
    if (!M::r32(cv + 0x70) || !mat) return;
    uint64_t name = brightness_name<M>(ctx, f, f + 0xA4);
    ctx->gpr[1] = f;
    ctx->gpr[3] = mat;
    ctx->gpr[4] = name;
    ctx->gpr[5] = f + 0xA0;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(mat) + 0x13C)));
    if ((uint32_t)ctx->gpr[3]) {
        uint32_t cls = M::r32(0x01991074);
        if (!cls) {
            ctx->gpr[1] = f;
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 00171758);
            M::w32(0x01991074, (uint32_t)ctx->gpr[3]);
            ctx->gpr[1] = f;
            D3_CALL(M, ctx, 001715A8);
            cls = M::r32(0x01991074);
        }
        bool is = !cls;
        for (uint32_t c = cls ? M::r32(mat + 0x34) : 0; c; c = M::r32(c + 0x40))
            if (c == cls) {
                is = true;
                break;
            }
        if (is) {
            name = brightness_name<M>(ctx, f, f + 0xAC);
            ctx->gpr[1] = f;
            ctx->gpr[3] = mat;
            ctx->gpr[4] = name;
            ctx->fpr[1] = (double)d3_rf<M>(0x0199B944);
            d3_icall<M>(ctx, M::r32(M::r32(M::r32(mat) + 0x1F4)));
        }
    }
    const uint32_t el = M::r32(cv + 0x70);
    ctx->gpr[1] = f;
    ctx->gpr[3] = mat;
    ctx->gpr[4] = 0;
    ctx->gpr[5] = 0;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(mat) + 0x174)));
    const uint32_t proxy = (uint32_t)ctx->gpr[3], hp = M::r32(el + 0x18), hit = hp ? M::r32(hp + 0x10) : 0xFFFFFFFFu;
    const float t[8] = { x, y, sx, sy, u, v, su, sv };
    add_material_tile<M>(ctx, f, el, proxy, hit, 0, t);
}

// 0063ECB0: a tile of a material turned about a point of it.
template <class M> inline void turned_material_tile(ppu_context* ctx, uint32_t sp, uint32_t cv, uint32_t mat, uint32_t pitch, uint32_t yaw,
                                                    uint32_t roll, float sx, float sy, float u, float v, float su, float sv, float ax, float ay)
{
    if (!mat) return;
    const uint32_t f = sp - 0x220;
    ctx->gpr[1] = f;
    ctx->gpr[3] = mat;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(mat) + 0x16C)));
    V4 t[4], m[4];
    about_point<M>(t, ax * sx, ay * sy, pitch, yaw, roll, 0x0063EC34, 0x0063EC70);
    const float one = d3_rf<M>(0x0063EC34), zero = d3_rf<M>(0x0063EC30);
    const float px = d3_rf<M>(cv + 0x40) + d3_rf<M>(cv + 0x50), py = d3_rf<M>(cv + 0x44) + d3_rf<M>(cv + 0x54);
    const V4 b[4] = { v4_ld<M>(0x0063EC70), v4_ld<M>(0x0063EC80), v4_ld<M>(0x0063EC90), (V4){ px, py, d3_rf<M>(cv + 0x58), one } };
    mul44(m, t, b);
    su = (double)zero - (double)su >= 0.0 ? one : su;
    sv = (double)zero - (double)sv >= 0.0 ? one : sv;
    push_transform<M>(ctx, f, M::r32(cv + 0x70), m);
    material_tile<M>(ctx, f, cv, mat, zero, zero, sx, sy, u, v, su, sv);
    pop_transform<M>(ctx, f, M::r32(cv + 0x70));
}

}  // namespace canvas
