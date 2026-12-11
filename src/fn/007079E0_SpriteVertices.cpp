// D3FN 007079E0 SpriteVertices ret=r3 unused=f1,v2 depth=2
// FDynamicSpriteEmitterData::GetVertexAndIndexData(this, vertices, indices, order): four vertices a sprite (17 floats
// each, 21 with the dynamic parameter) and, when asked, six indices.
// Emitters with a camera offset (+0xFC) are left to the lifted body: no recording has one.
// f1, v2 stay unused=: the original's are the last sprite's scratch in its loop, which this does not keep.
#include "d3/particle.h"

void func_007079E0_lifted(ppu_context*);

namespace {
enum : uint32_t {
    // FDynamicSpriteEmitterData
    kTransform = 0x0C,          // an object with the local-to-world matrix at +0x10
    kFlags = 0x6C,              // bit 31: the vertices have the dynamic parameter
    kCount = 0x88,
    kStride = 0x8C,
    kParticles = 0x90,
    kPlaces = 0x9C,             // u16 each
    kScale = 0xB0,              // FVector
    kAlign = 0xD4,              // u8: 0 square, 1 rectangle, 2 velocity...
    kLocal = 0xD8,
    kFlipOn = 0xDC,
    kFlipSquare = 0xE0,
    kMaxCount = 0xEC,
    kOrbit = 0xF4,              // payloads' offsets
    kDynamic = 0xF8,
    kCamera = 0xFC,

    kCorners = 0x015EC0EC,      // which texture corner, 4 ints for each of the 4 flips
    kUVs = 0x01A24F00,          // FVector2D[4]
    kZero = 0x00707970,         // 0, 1
};

// a vertex: position 3, old position 3, size 3, rotation, corner, colour 4, u, v, (dynamic 4)
#if D3P_X86
struct Sprite {
    __m256i a, b;
};
template <class M> inline Sprite sprite(uint32_t p, d3p_v4 pos, d3p_v4 old, d3p_v4 size)
{
    const __m128i swap = d3p_swapmask();
    const __m128i x = _mm_shuffle_epi8(_mm_castps_si128(pos), swap), y = _mm_shuffle_epi8(_mm_castps_si128(old), swap),
                  z = _mm_shuffle_epi8(_mm_castps_si128(size), swap);
    __m128i color;
    M::rd(p + kPColor, &color, 16);
    uint32_t rot;
    M::rd(p + kPRotation, &rot, 4);
    const __m128i v0 = _mm_castps_si128(_mm_insert_ps(_mm_castsi128_ps(x), _mm_castsi128_ps(y), 0x30));      // pos xyz, old x
    const __m128i v1 = _mm_unpacklo_epi64(_mm_srli_si128(y, 4), z);                                          // old yz, size xy
    // size z, rotation, corner (put in later), colour r
    const __m128i head = _mm_insert_epi32(_mm_srli_si128(z, 8), (int)rot, 1);
    const __m128i w2 = _mm_unpacklo_epi64(head, _mm_slli_si128(color, 4));
    const __m128i w3 = _mm_srli_si128(color, 4);                                                             // colour gba, u
    return { _mm256_set_m128i(v1, v0), _mm256_set_m128i(w3, w2) };
}
#endif
}  // namespace

template <class M> void d3_SpriteVertices(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    uint32_t out = (uint32_t)ctx->gpr[4], index = (uint32_t)ctx->gpr[5];
    const uint32_t order = (uint32_t)ctx->gpr[6];
    const int32_t all = (int32_t)M::r32(self + kCount), most = (int32_t)M::r32(self + kMaxCount);
    const int32_t count = most < 0 || !(all > most) ? all : most;
    ctx->gpr[3] = 1;
    if (count <= 0) return;
    if (M::r32(self + kCamera)) {
        ctx->gpr[3] = self;
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x007079E0u);
        else {
            func_007079E0_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint32_t align = M::r8(self + kAlign);
    const bool square = align == 0, flip_on = M::r32(self + kFlipOn) == 1;
    const bool flip_square = square && M::r32(self + kFlipSquare) == 1;
    const bool dynamic = (M::r32(self + kFlags) >> 31) != 0;
    const uint32_t size_of = dynamic ? 84 : 68;
    const uint32_t stride = M::r32(self + kStride), data = M::r32(self + kParticles), places = M::r32(self + kPlaces);
    const uint32_t orbit = M::r32(self + kOrbit);
    const int32_t dynamic_off = (int32_t)M::r32(self + kDynamic);
    const bool turn = orbit && M::r32(self + kLocal) == 0;
    const d3p_v4 scale = d3p_ld3<M>(self + kScale);
    d3p_v4 m0 = d3p_zero(), m1 = m0, m2 = m0;
    if (turn) {
        const uint32_t t = M::r32(self + kTransform);
        m0 = d3p_ld3<M>(t + 0x10);
        m1 = d3p_ld3<M>(t + 0x20);
        m2 = d3p_ld3<M>(t + 0x30);
    }
    uint32_t dyn[4];
    for (int k = 0; k < 4; k++) M::rd(kZero + 4, &dyn[k], 4);
    uint64_t uvs[4][4];
    uint32_t have = 0;
    uint32_t zero4, corner[4];
    M::rd(kZero, &zero4, 4);
    M::rd(kZero + 4, &corner[1], 4);
    corner[0] = zero4;
    corner[2] = __builtin_bswap32(0x40000000u);
    corner[3] = __builtin_bswap32(0x40400000u);

    uint32_t place = (order ? M::r32(order) : 0) << 1;
    uint32_t p = data + stride * M::r16(places + place);
    for (int32_t i = 0; i < count; i++) {
        uint32_t next = p;
        if (i + 1 < count) {
            place = (order ? M::r32(order + (uint32_t)(i + 1) * 8) : (uint32_t)(i + 1)) << 1;
            next = data + stride * M::r16(places + place);
            d3p_prefetch<M>(next + 0x10);
            d3p_prefetch<M>(next + 0x60);
            if (orbit) d3p_prefetch<M>(next + orbit + 0x30);
        }
        d3p_v4 size = d3p_mul(d3p_ld3<M>(p + kPSize), scale);
        uint32_t flip = 0;
        float sx = d3p_x(size), sy = d3p_y(size);
        if (flip_on) {
            const bool fx = sx < 0.0f, fy = flip_square ? fx : sy < 0.0f;
            flip = (fx ? 1u : 0u) | (fy ? 2u : 0u);
            sy = fabsf(sy);
            sx = fabsf(sx);
        }
        if (square) sy = sx;
        d3p_v4 pos = d3p_ld3<M>(p + kPLocation), old = d3p_ld3<M>(p + kPOldLocation);
        d3p_v4 off = d3p_zero();
        if (orbit) {
            off = d3p_ld3<M>(p + orbit + kOOffset);
            if (turn) {
                d3p_v4 t = d3p_mul(d3p_splat<1>(off), m1);
                t = d3p_madds(d3p_splat<0>(off), m0, t);
                off = d3p_madds(d3p_splat<2>(off), m2, t);
            }
            pos = d3p_add(pos, off);
            old = d3p_add(old, d3p_ld3<M>(p + orbit + kOPreviousOffset));
        }
        if (dynamic_off > 0) M::rd(p + (uint32_t)dynamic_off, dyn, 16);
        if (!(have >> flip & 1)) {
            have |= 1u << flip;
            for (uint32_t k = 0; k < 4; k++) M::rd(kUVs + (M::r32(kCorners + flip * 16 + k * 4) << 3), &uvs[flip][k], 8);
        }
#if D3P_X86
        size = _mm_insert_ps(_mm_insert_ps(size, _mm_set_ss(sx), 0x00), _mm_set_ss(sy), 0x10);
        const Sprite s = sprite<M>(p, pos, old, size);
        for (uint32_t k = 0; k < 4; k++) {
            M::wr(out, &s.a, 32);
            M::wr(out + 32, &s.b, 32);
            M::wr(out + 0x28, &corner[k], 4);
            M::wr(out + 0x3C, &uvs[flip][k], 8);
            if (dynamic) M::wr(out + 0x44, dyn, 16);
            out += size_of;
        }
#else
        uint32_t v[21] = { d3p_wsb(pos.f[0]), d3p_wsb(pos.f[1]), d3p_wsb(pos.f[2]), d3p_wsb(old.f[0]), d3p_wsb(old.f[1]), d3p_wsb(old.f[2]),
                           d3p_wsb(sx), d3p_wsb(sy), d3p_wsb(size.f[2]) };
        M::rd(p + kPRotation, &v[9], 4);
        M::rd(p + kPColor, &v[11], 16);
        memcpy(&v[17], dyn, 16);
        for (uint32_t k = 0; k < 4; k++) {
            v[10] = corner[k];
            memcpy(&v[15], &uvs[flip][k], 8);
            M::wr(out, v, size_of);
            out += size_of;
        }
#endif
        if (index) {
            const uint16_t b = (uint16_t)(i * 4);
            M::w16(index, b);
            M::w16(index + 2, (uint16_t)(b + 2));
            M::w16(index + 4, (uint16_t)(b + 3));
            M::w16(index + 6, b);
            M::w16(index + 8, (uint16_t)(b + 1));
            M::w16(index + 10, (uint16_t)(b + 2));
            index += 12;
        }
        if (orbit) d3p_st3<M>(p + orbit + kOPreviousOffset, off);
        p = next;
    }
}
template void d3_SpriteVertices<MemDirect>(ppu_context*);
template void d3_SpriteVertices<MemOverlay>(ppu_context*);
