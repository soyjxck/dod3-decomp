// The compact box tree of a static mesh's collision (the engine's TkDOPTreeCompact), as the two walks of it
// (func_012B1FF8, a line; func_012B32D0, a moving box) read it.
//
// The tree:      +0 nodes (6 bytes each), +4 their number, +10 triangles (8 bytes: three vertex numbers, material)
// A node's six bytes say, for each of its box's six sides, which child has a smaller box there and by how much
// (below 128: the second child, from 128: the first). Node i's children are 2i+1 and 2i+2, and the last one is a leaf.
//
// The query ("check", on the caller's stack, 16-byte aligned):
//   +00 provider (+00 component, +0C vertex buffer: +1C data, +20 stride; +10 local to world)
//   +08 the tree, +0C its triangle array, +10 the result, +14 trace flags (0x200: stop at any hit)
//   +20 start, +2C end, +40 direction, +50 1 / direction, +60 what a box grows by, +6C the normal found
//   a moving box too: +80 its extent (pointer), +84 extent in the mesh's space, +90 +9C +A8 its axes
// The result: +20 time, +24 item, +28 material, +2C physical material
//
// A node in flight ("bounds", on the caller's stack): +00 box (min, max), +20 node, +24 first triangle, +28 how many
#pragma once
#include "cpu/decomp.h"
#include "d3/vec3_exact.h"
#if defined(__AVX2__) && defined(__FMA__)
#include <immintrin.h>
#endif

namespace kdop {

enum : uint32_t {
    kProvider = 0x00, kTree = 0x08, kTriangles = 0x0C, kResult = 0x10, kFlags = 0x14, kStart = 0x20, kEnd = 0x2C, kDir = 0x40, kInvDir = 0x50,
    kGrow = 0x60, kNormal = 0x6C,
    kExtent = 0x80, kLocalExtent = 0x84, kAxisX = 0x90, kAxisY = 0x9C, kAxisZ = 0xA8,
    kTime = 0x20, kItem = 0x24, kMaterial = 0x28, kPhysMaterial = 0x2C,
    kBoundsNode = 0x20, kBoundsFirst = 0x24, kBoundsCount = 0x28,
    kStopAtAnyHit = 0x200,
};

// What the engine asks at a hit: the material from the component (its vtable's slot 0x288), and func_012B1B70 for the
// physical material, with the point of the hit in memory. provider: in guest memory.
template <class M>
__attribute__((noinline)) void ask(ppu_context* ctx, uint32_t provider, uint32_t triangle, uint32_t material, const d3v::V3& point, uint32_t* mat,
                                   uint32_t* phys)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x100;
    const uint32_t at = (uint32_t)sp - 0x40;
    d3_wf<M>(at, point.x);
    d3_wf<M>(at + 4, point.y);
    d3_wf<M>(at + 8, point.z);
    const uint32_t component = M::r32(provider);
    ctx->gpr[3] = component;
    ctx->gpr[4] = material;
    d3_icall<M>(ctx, M::r32(M::r32(M::r32(component) + 0x288)));
    *mat = (uint32_t)ctx->gpr[3];
    ctx->gpr[3] = provider;
    ctx->gpr[4] = at;
    ctx->gpr[5] = triangle;
    ctx->gpr[6] = material;
    D3_CALL(M, ctx, 012B1B70);
    *phys = (uint32_t)ctx->gpr[3];
    ctx->gpr[1] = sp;
}

// The original picks vector lanes with mask tables that the program fills in at its start. Here the lanes are fixed, so
// look that the tables are what they should be (if not, the caller runs the lifted code). The line walk uses one more.
template <class M> inline bool masks_ready(bool line)
{
    auto is = [](uint32_t ea, uint64_t a, uint64_t b) { return ((M::r64(ea) ^ a) | (M::r64(ea + 8) ^ b)) == 0; };
    return is(0x1A1B190, 0x00000000FFFFFFFFull, 0xFFFFFFFF00000000ull) && is(0x1A1B1A0, ~0ull, 0) && is(0x1A1B1C0, ~0ull, 0xFFFFFFFF00000000ull) &&
           (!line || is(0x1A1B1B0, ~0ull, 0xFFFFFFFF00000000ull));
}

#if defined(__AVX2__) && defined(__FMA__)
// Constants of the node boxes, from the executable: 127.5, 0.5, -0.5, 1/127, -1/254, -1/127.
struct Split {
    __m256 middle, up, down, scale, shift, scale2;
    bool ready = false;
    template <class M> static __m256 wide(uint32_t ea)
    {
        __m128i v;
        M::rd(ea, &v, 16);
        v = _mm_shuffle_epi8(v, _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12));
        return _mm256_castsi256_ps(_mm256_broadcastsi128_si256(v));
    }
    template <class M> __attribute__((noinline)) void load()
    {
        ready = true;
        middle = wide<M>(0x15D4B20), up = wide<M>(0x15D4B30), down = wide<M>(0x15D4B40), scale = wide<M>(0x15D4B50);
        shift = wide<M>(0x15D4B60), scale2 = wide<M>(0x15D4B70);
    }
};

// A box is min in the low half and max in the high half (x y z, and 0). The boxes of a node's two children.
template <class M> inline void children(const Split& k, uint32_t node, __m256 box, __m256* first, __m256* second)
{
    uint64_t w;
    M::rd(node & ~3u, &w, 8);
    const __m128i six = _mm_srl_epi64(_mm_cvtsi64_si128((long long)w), _mm_cvtsi32_si128((int)(node & 2) * 8));
    const __m128i z = _mm_shuffle_epi8(six, _mm_setr_epi8(0, 1, 2, -1, 3, 4, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1));
    const __m256 b = _mm256_sub_ps(_mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(z)), k.middle);
    const __m256 size = _mm256_sub_ps(_mm256_permute2f128_ps(box, box, 1), box);
    *first = _mm256_fmadd_ps(_mm256_fmadd_ps(_mm256_max_ps(b, k.up), k.scale, k.shift), size, box);
    *second = _mm256_fmadd_ps(_mm256_fmadd_ps(_mm256_min_ps(b, k.down), k.scale2, k.shift), size, box);
}

// Six floats as a box, and four floats (from a multiple of 16, as lvx).
template <class M> inline __m256 six(uint32_t ea)
{
    uint64_t a, b, c;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 8);
    M::rd(ea + 16, &c, 8);
    const __m128i lo = _mm_set_epi64x((long long)b, (long long)a), hi = _mm_cvtsi64_si128((long long)c);
    const __m128i swap = _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, -1, -1, -1, -1);
    const __m128i mn = _mm_shuffle_epi8(lo, swap), mx = _mm_shuffle_epi8(_mm_alignr_epi8(hi, lo, 12), swap);
    return _mm256_castsi256_ps(_mm256_set_m128i(mx, mn));
}
template <class M> inline __m128 four(uint32_t ea)
{
    __m128i v;
    M::rd(ea & ~15u, &v, 16);
    return _mm_castsi128_ps(_mm_shuffle_epi8(v, _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)));
}
#endif

}  // namespace kdop
