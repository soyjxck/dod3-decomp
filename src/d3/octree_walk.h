// A line (or moving box) check through the world's octree, node by node: each component once (its tag), its owner, its
// box against the path, the filters, then the component's own check; a hit goes to the front of the list. Then the
// child nodes the path meets. The engine's is func_00534408, the pawns' func_009417D0; they are the same, except for
// where their constants are.
//   the node: +0 components, +4 their number, +C its eight children (16 bytes each)
//   the query: +C list of hits, +10 memory stack, +20 start, +2C flags, +30 1 / direction, +3C the asking actor,
//      +40 extent, +7C end, +A4 the path's box
//   the node's centre and half size
// (in r4 r5 r6 for the pawns', in r3 r4 r5 for the engine's)
// Here the calls to itself are plain calls, the two small filters are inside, and UStaticMeshComponent's check
// (slot 194, then 2B8) is called directly.
#pragma once
#include "d3/vec3_exact.h"

namespace octree {
enum : uint32_t {
    kTag = 0x01990DD8,                                                  // the number of the check that runs
    kOwner = 0x4C, kSeen = 0x58, kOrigin = 0x5C, kExtent = 0x68, kFlags = 0x12C,        // a component
    kActorOwner = 0x98, kActorFlags = 0xB0,
    kList = 0xC, kStack = 0x10, kStart = 0x20, kTrace = 0x2C, kInv = 0x30, kSource = 0x3C, kGrow = 0x40, kEnd = 0x7C, kMin = 0xA4, kMax = 0xB0,
    kThroughLod = 0x006A1A74, kStaticMesh = 0x0069C870,                 // the usual functions in slots 194 and 2B8
};

template <class M> inline void fetch(uint32_t ea)
{
#if defined(__AVX2__)
    if constexpr (!M::overlay) _mm_prefetch((const char*)MemDirect::at(ea), _MM_HINT_T0);
#endif
}

#if defined(__AVX2__) && defined(__FMA__)
using namespace d3v;

template <class M> inline __m128 four(uint32_t ea)      // as lvx
{
    __m128i v;
    M::rd(ea & ~15u, &v, 16);
    return _mm_castsi128_ps(_mm_shuffle_epi8(v, _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)));
}

// HALF: where the constant 0.5 of this copy is. FRAME: the size of its frame.
template <class M, uint32_t HALF, uint32_t FRAME> struct Walk {
    ppu_context* ctx;
    uint32_t query, frame;
    bool ready = false, tree_ready = false;
    __m128 start, inv, grow, one, half, mn, mx;

    void numbers()
    {
        if (ready) return;
        ready = true;
        start = four<M>(query + kStart), inv = four<M>(query + kInv), grow = four<M>(query + kGrow);
        one = _mm_castsi128_ps(_mm_insert_epi32(_mm_setzero_si128(), (int)M::r32(0x15FBEDC), 3));
    }

    // Does the path meet the box from lo to hi (both grown already)? A comparison with "not a number" is false, so
    // such a box counts as met.
    bool meets(__m128 lo, __m128 hi) const
    {
        const __m128 a = _mm_mul_ps(_mm_sub_ps(lo, start), inv), b = _mm_mul_ps(_mm_sub_ps(hi, start), inv);
        __m128 in = _mm_blend_ps(_mm_min_ps(a, b), _mm_setzero_ps(), 8), out = _mm_blend_ps(_mm_max_ps(a, b), one, 8);
        in = _mm_max_ps(in, _mm_movehl_ps(in, in));
        out = _mm_min_ps(out, _mm_movehl_ps(out, out));
        in = _mm_max_ss(in, _mm_shuffle_ps(in, in, 1));
        out = _mm_min_ss(out, _mm_shuffle_ps(out, out, 1));
        return !_mm_comigt_ss(in, out) || (_mm_movemask_ps(_mm_cmp_ps(a, b, _CMP_UNORD_Q)) & 7);
    }

    // True: stop the whole walk.
    bool component(uint32_t c)
    {
        const uint32_t tag = M::r32(kTag);
        if (M::r32(c + kSeen) == tag) return false;
        M::w32(c + kSeen, tag);
        const uint32_t owner = M::r32(c + kOwner);
        if (!owner || owner == M::r32(query + kSource)) return false;
        numbers();
        const __m128 o = load3<M>(c + kOrigin), e = load3<M>(c + kExtent);
        if (!meets(_mm_sub_ps(_mm_sub_ps(o, e), grow), _mm_add_ps(_mm_add_ps(o, e), grow))) return false;
        const uint32_t flags = M::r32(c + kFlags);
        if (!(flags & 1u << 24) || !(flags & 1u << 28) || !(M::r32(owner + kActorFlags) & 8)) return false;
        const uint32_t source = M::r32(query + kSource);
        for (uint32_t a = source; a; a = M::r32(a + kActorOwner))
            if (a == owner) return false;
        for (uint32_t a = owner; a; a = M::r32(a + kActorOwner))
            if (a == source) return false;
        ctx->gpr[3] = owner, ctx->gpr[4] = c, ctx->gpr[5] = source, ctx->gpr[6] = M::r32(query + kTrace);
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(owner) + 0x1B4)));
        if (!(uint32_t)ctx->gpr[3]) return false;

        const uint32_t result = frame + 0xA0;
        M::fill(result, 0, 76);
        M::w32(result + 0x24, 0xFFFFFFFFu);
        M::w32(result + 0x44, 0xFFFFFFFFu);
        const uint32_t vt = M::r32(c), code = M::r32(M::r32(vt + 0x194));
        ctx->gpr[3] = c, ctx->gpr[4] = result, ctx->gpr[5] = query + kEnd, ctx->gpr[6] = query + kStart, ctx->gpr[7] = query + kGrow;
        ctx->gpr[8] = M::r32(query + kTrace);
        if (code == kThroughLod) {
            const uint32_t inner = M::r32(M::r32(vt + 0x2B8));
            ctx->gpr[9] = 0;
            ctx->gpr[1] -= 0x70;
            if (inner == kStaticMesh) D3_CALL(M, ctx, 0069C870);
            else d3_icall<M>(ctx, inner);
            ctx->gpr[1] += 0x70;
        } else {
            d3_icall<M>(ctx, code);
        }
        if ((uint32_t)ctx->gpr[3]) return false;

        const uint32_t stack = M::r32(query + kStack);
        uint32_t at = (M::r32(stack) + 7) & ~7u;
        if (at + 76 > M::r32(stack + 4)) {
            ctx->gpr[3] = stack, ctx->gpr[4] = 84;
            D3_CALL(M, ctx, 0013D9C0);
            at = (M::r32(stack) + 7) & ~7u;
        }
        M::w32(stack, at + 76);
        if (at) M::move(at, result, 76);
        M::w32(at, M::r32(query + kList));
        M::w32(query + kList, at);
        return (M::r32(query + kTrace) & 0x200) != 0;
    }

    void node(uint32_t n, __m128 box)
    {
        // The original saves registers here. Functions below read stale bytes of their frames (in lanes that they do
        // not use), so leave something written, as it does.
        M::fill(frame + 0xF0, 0, FRAME - 0xF0);
        const uint32_t count = M::r32(n + 4), first = M::r32(n), kids = M::r32(n + 12);
        for (int32_t i = 0; i < (int32_t)count && i < 6; i++) fetch<M>(M::r32(first + 4 * i) + kSeen);
        unsigned which = 0;
        if (kids) {
            fetch<M>(kids);
            if (!tree_ready) {
                tree_ready = true;
                mn = load3<M>(query + kMin), mx = load3<M>(query + kMax);
            }
            const int hi = _mm_movemask_ps(_mm_cmp_ps(mx, box, _CMP_NLE_UQ)), lo = _mm_movemask_ps(_mm_cmp_ps(mn, box, _CMP_NGT_UQ));
            which = ((hi & 1 ? 0xF0u : 0u) | (lo & 1 ? 0x0Fu : 0u)) & ((hi & 2 ? 0xCCu : 0u) | (lo & 2 ? 0x33u : 0u)) & ((hi & 4 ? 0xAAu : 0u) | (lo & 4 ? 0x55u : 0u));
        }
        for (int32_t i = 0; i < (int32_t)count; i++)
            if (component(M::r32(M::r32(n) + 4 * (uint32_t)i))) {
                stopped = true;
                return;
            }
        if (!which) return;
        numbers();
        const __m128 h = _mm_fmadd_ps(_mm_shuffle_ps(box, box, 0xFF), four<M>(HALF), _mm_set1_ps(-0.0f));
        const __m128 size = _mm_shuffle_ps(box, box, 0xFF), low = _mm_sub_ps(box, h);
        while (which) {
            const unsigned k = 31 - __builtin_clz(which);       // 7 first
            which &= ~(1u << k);
            const __m128i bit = _mm_setr_epi32(k & 4 ? -1 : 0, k & 2 ? -1 : 0, k & 1 ? -1 : 0, 0);
            const __m128 b = _mm_add_ps(low, _mm_and_ps(size, _mm_castsi128_ps(bit)));
            if (!meets(_mm_sub_ps(_mm_sub_ps(b, h), grow), _mm_add_ps(_mm_add_ps(b, h), grow))) continue;
            // (the stack goes down by a frame a level, as in the original)
            ctx->gpr[1] -= FRAME, frame -= FRAME;
            node(M::r32(n + 12) + k * 16, b);
            ctx->gpr[1] += FRAME, frame += FRAME;
            if (stopped) return;
            if (M::r32(query + kList) && (M::r32(query + kTrace) & 0x200)) {
                stopped = true;
                return;
            }
        }
    }
    bool stopped = false;
};
#endif

#if defined(__AVX2__) && defined(__FMA__)
// FIRST: the register of the node; the query and the box follow.
template <class M, uint32_t HALF, uint32_t FRAME, int FIRST> inline void check(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    Walk<M, HALF, FRAME> w;
    w.ctx = ctx, w.query = (uint32_t)ctx->gpr[FIRST + 1], w.frame = (uint32_t)sp - FRAME;
    const uint32_t node = (uint32_t)ctx->gpr[FIRST];
    const __m128 box = M::r32(node + 12) ? four<M>((uint32_t)ctx->gpr[FIRST + 2]) : _mm_setzero_ps();      // (not read without children)
    ctx->gpr[1] = sp - FRAME;
    w.node(node, box);
    ctx->gpr[1] = sp;
}
#endif
}  // namespace octree
