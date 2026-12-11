// D3FN 0069C870 StaticMeshLineCheck ret=r3 unused=f1 depth=3
// UStaticMeshComponent::LineCheck(Result, End, Start, Extent, flags, LOD): a line or a moving box against the mesh's
// triangles. 1: nothing hit. The original turns the component's matrix around once for a line and three times for a
// box, and hands everything on in memory; here once, and in variables (d3/kdop_walk.h has the walks).
// Left to the lifted code: the simple collision shapes, meshes with several instances, and a component whose matrix
// does not come from where it usually does.
// f1 stays unused=: on a miss the original's is what its kDOP walk (012B2A18, 012B32D0) leaves, inside kdop_walk.h.
#include "d3/simd.h"
#include "d3/kdop_walk.h"

void func_0069C870_lifted(ppu_context* ctx);

namespace {
#if D3_AVX2
using namespace kdop;
using namespace d3v;

enum : uint32_t {
    kOwner = 0x4C, kDeterminant = 0x80, kLocalToWorld = 0x90, kMesh = 0x1EC,            // the component
    kLods = 0x3C, kMeshTree = 0x80, kMeshTriangles = 0x8C, kMeshCount = 0x90, kMeshBox = 0xA0, kSimpleLine = 0xFC, kSimpleBox = 0x100,  // the mesh
    kReturnsZero = 0x000C4800, kGivesLocalToWorld = 0x00F5E33C,                         // the usual functions in slots 1FC and 204
    kConst = 0x0069C848, kConstQuery = 0x012B1730, kConstBox = 0x0115BBD0, kConstAxes = 0x01A1B230, kConstLine = 0x0023CE30,
};

// The vector instructions, as the lifted code has them.
inline __m128 madd(__m128 a, __m128 c, __m128 b) { return _mm_fmadd_ps(a, c, b); }
inline __m128 nmsub(__m128 a, __m128 c, __m128 b) { return _mm_xor_ps(_mm_fmsub_ps(a, c, b), _mm_set1_ps(-0.0f)); }
inline __m128 swap2(__m128 a) { return _mm_shuffle_ps(a, a, 0x4E); }
inline __m128 swap1(__m128 a) { return _mm_shuffle_ps(a, a, 0xB1); }
inline __m128 turn(__m128 a) { return _mm_shuffle_ps(a, a, 0x1B); }
template <int I> inline __m128 lane(__m128 a) { return _mm_shuffle_ps(a, a, I * 0x55); }
inline __m128 splat(float f) { return _mm_set1_ps(f); }

struct Inverse {
    __m128 r0, r1, r2, r3, det, rcp;        // not yet divided by det

    void make(__m128 m0, __m128 m1, __m128 m2, __m128 m3)
    {
        _MM_TRANSPOSE4_PS(m0, m1, m2, m3);
        const __m128 z = _mm_setzero_ps();
        __m128 v2 = m0, v3 = swap2(m1), v6 = m2, v7 = swap2(m3);
        __m128 v11 = madd(v6, v7, z), v5 = madd(v3, v6, z), v14 = swap2(v3);
        v6 = swap2(v6);
        v14 = madd(v14, v7, z);
        __m128 v13 = swap1(v11), v1 = swap1(v5);
        v11 = turn(v11);
        __m128 v0 = nmsub(v3, v13, z);
        v5 = turn(v5);
        v13 = nmsub(v2, v13, z);
        __m128 v8 = swap1(v14);
        v0 = madd(v3, v11, v0);
        v11 = madd(v2, v11, v13);
        v13 = madd(v2, v7, z);
        __m128 v9 = madd(v7, v1, v0);
        v0 = turn(v14);
        v14 = madd(v2, v8, z);
        v9 = nmsub(v7, v5, v9);
        v14 = nmsub(v2, v0, v14);
        v8 = madd(v6, v8, v9);
        v9 = swap2(v11);
        v11 = madd(v2, v1, z);
        v1 = swap1(v13);
        v13 = turn(v13);
        v9 = nmsub(v6, v1, v9);
        v8 = nmsub(v6, v0, v8);
        v0 = madd(v2, v3, z);
        v5 = nmsub(v2, v5, v11);
        v11 = swap2(v14);
        v14 = madd(v2, v6, z);
        v9 = madd(v6, v13, v9);
        v2 = madd(v2, v8, z);
        const __m128 v15 = swap1(v0), v10 = swap1(v14), v12 = turn(v14);
        v0 = turn(v0);
        v5 = swap2(v5);
        v11 = nmsub(v7, v15, v11);
        v5 = madd(v6, v15, v5);
        v9 = madd(v7, v10, v9);
        det = _mm_add_ps(_mm_add_ps(lane<0>(v2), lane<1>(v2)), _mm_add_ps(lane<2>(v2), lane<3>(v2)));
        v11 = madd(v7, v0, v11);
        v7 = nmsub(v7, v12, v9);
        v5 = nmsub(v6, v0, v5);
        v6 = madd(v3, v1, v11);
        v5 = nmsub(v3, v10, v5);
        v6 = nmsub(v3, v13, v6);
        v3 = madd(v3, v12, v5);
        r0 = v8, r1 = v7, r2 = v6, r3 = v3;
        rcp = _mm_div_ps(splat(1.0f), det);
    }
    // one: the constant 1 (the original has two of them)
    __m128 scale(float one) const
    {
        const __m128 k = madd(nmsub(det, rcp, splat(one)), rcp, rcp);
        return _mm_blendv_ps(rcp, k, _mm_cmp_ps(k, k, _CMP_EQ_OQ));
    }
};

template <class M> inline __m128 at4(uint32_t ea)      // four floats anywhere
{
    uint64_t a, b;
    M::rd(ea, &a, 8);
    M::rd(ea + 8, &b, 8);
    return _mm_castsi128_ps(_mm_shuffle_epi8(_mm_set_epi64x((long long)b, (long long)a), _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12)));
}
inline V3 v3(__m128 v)
{
    alignas(16) float f[4];
    _mm_store_ps(f, v);
    return { f[0], f[1], f[2] };
}

// The query, and the best hit so far, in variables. at: 0x100 bytes of this function's frame, for what must be in
// guest memory at a hit.
template <class M> struct HostCheck {
    bool stop;
    __m128 start_, dir_, inv_, grow_;
    V3 s, e, local, ext, axes[3];
    uint32_t triangle_data, vb;
    uint32_t component, mesh_, lod, at;
    bool written = false;
    // the hit
    float time_;
    V3 normal;
    uint32_t material, phys;

    __m128 start() const { return start_; }
    __m128 dir() const { return dir_; }
    __m128 inv() const { return inv_; }
    __m128 grow() const { return grow_; }
    V3 start3() const { return s; }
    V3 end3() const { return e; }
    V3 local_extent() const { return local; }
    V3 axis(int i) const { return axes[i]; }
    V3 extent() const { return ext; }
    float time() const { return time_; }
    void mesh(uint32_t* triangles, uint32_t* vertices, uint32_t* stride) const
    {
        *triangles = M::r32(triangle_data);
        *vertices = M::r32(vb + 0x1C);
        *stride = M::r32(vb + 0x20);
    }
    static void put(uint32_t ea, const V3& v)
    {
        d3_wf<M>(ea, v.x);
        d3_wf<M>(ea + 4, v.y);
        d3_wf<M>(ea + 8, v.z);
    }
    sat::Addresses numbers(ppu_context*)
    {
        if (!written) {
            written = true;
            put(at, s), put(at + 12, e), put(at + 24, ext), put(at + 36, axes[0]), put(at + 48, axes[1]), put(at + 60, axes[2]);
        }
        return { at + 36, at + 48, at + 60, at + 24, at, at + 12 };
    }
    __attribute__((noinline)) void take(ppu_context* ctx, uint32_t triangle, uint32_t mat_index, float t, const V3& n, const V3& p)
    {
        // the provider (component, mesh, LOD, vertex buffer, matrix, determinant)
        const uint32_t provider = at + 0x60;
        M::w32(provider, component);
        M::w32(provider + 4, mesh_);
        M::w32(provider + 8, lod);
        M::w32(provider + 12, vb);
        M::w32(provider + 16, component + kLocalToWorld);
        M::w32(provider + 20, M::r32(component + kDeterminant));
        time_ = t;
        normal = n;
        ask<M>(ctx, provider, triangle, mat_index, p, &material, &phys);
    }
};

// The line against the whole mesh's box (func_012B2A18): true if the tree is worth walking.
template <class M> inline bool line_meets(uint32_t mesh, const V3& s, const V3& d, const V3& inv)
{
    const V3 mn = rd3<M>(mesh + kMeshBox), mx = rd3<M>(mesh + kMeshBox + 12);
    const float zero = d3_rf<M>(kConstLine);
    float tx = zero, ty = zero, tz = zero;
    bool inside = true;
    auto side = [&](float at, float lo, float hi, float way, float over, float& t) {
        if (!(at >= lo)) {
            if (way <= zero) return false;
            t = (lo - at) * over;
            inside = false;
        } else if (!(at <= hi)) {
            if (way >= zero) return false;
            t = (hi - at) * over;
            inside = false;
        }
        return true;
    };
    if (!side(s.x, mn.x, mx.x, d.x, inv.x, tx) || !side(s.y, mn.y, mx.y, d.y, inv.y, ty) || !side(s.z, mn.z, mx.z, d.z, inv.z, tz)) return false;
    if (inside) return true;
    float t = tx - ty >= 0.0f ? tx : ty;
    t = t - tz >= 0.0f ? t : tz;
    if (t < zero || t > d3_rf<M>(kConstLine + 4)) return false;
    const V3 p = { fma1(d.x, t, s.x), fma1(d.y, t, s.y), fma1(d.z, t, s.z) };
    const float eps = d3_rf<M>(kConstLine + 8);
    return !(p.x <= mn.x - eps) && !(p.x >= mx.x + eps) && !(p.y <= mn.y - eps) && !(p.y >= mx.y + eps) && !(p.z <= mn.z - eps) && !(p.z >= mx.z + eps);
}

// The moving box likewise (inside the original).
template <class M> inline bool box_meets(uint32_t mesh, const V3& s, const V3& d, const V3& inv, const V3& g, float zero, float one)
{
    const V3 a = rd3<M>(mesh + kMeshBox), b = rd3<M>(mesh + kMeshBox + 12);
    const V3 mn = { a.x - g.x, a.y - g.y, a.z - g.z }, mx = { b.x + g.x, b.y + g.y, b.z + g.z };
    float tx = zero, ty = zero, tz = zero;
    bool inside = true;
    if (!(s.x >= mn.x)) {
        if (d.x <= zero) return false;
        tx = (mn.x - s.x) * inv.x;
        inside = false;
    } else if (!(s.x <= mx.x)) {
        if (!(d.x < zero)) return false;
        tx = (mx.x - s.x) * inv.x;
        inside = false;
    }
    if (!(s.y >= mn.y)) {
        if (d.y <= zero) return false;
        ty = (mn.y - s.y) * inv.y;
        inside = false;
    } else if (!(s.y <= mx.y)) {
        if (d.y >= zero) return false;
        ty = (mx.y - s.y) * inv.y;
        inside = false;
    }
    if (!(s.z >= mn.z)) {
        if (d.z <= zero) return false;
        tz = (mn.z - s.z) * inv.z;
        inside = false;
    } else if (!(s.z <= mx.z)) {
        if (d.z >= zero) return false;
        tz = (mx.z - s.z) * inv.z;
        inside = false;
    }
    if (inside) return true;
    float t = tx - ty >= 0.0f ? tx : ty;
    t = t - tz >= 0.0f ? t : tz;
    if (t < zero || t > one) return false;
    const V3 p = { fma1(d.x, t, s.x), fma1(d.y, t, s.y), fma1(d.z, t, s.z) };
    const float eps = d3_rf<M>(kConst + 0x18);
    return !(p.x <= mn.x - eps) && !(p.x >= mx.x + eps) && !(p.y <= mn.y - eps) && !(p.y >= mx.y + eps) && !(p.z <= mn.z - eps) && !(p.z >= mx.z + eps);
}

// The extent's half size in the mesh's space: the box's eight corners through the inverse matrix (func_00104450).
inline V3 local_extent(__m128 r0, __m128 r1, __m128 r2, __m128 r3, const V3& ext, float half)
{
    const __m128 m = splat(-0.0f), zn = splat(-ext.z), zp = splat(ext.z);
    const __m128 x0 = madd(splat(-ext.x), r0, m), x1 = madd(splat(ext.x), r0, m);
    const __m128 y0 = splat(-ext.y), y1 = splat(ext.y);
    const __m128 a = madd(y0, r1, x0), b = madd(y1, r1, x0), c = madd(y0, r1, x1), d = madd(y1, r1, x1);
    const __m128 p[8] = { _mm_add_ps(madd(zn, r2, a), r3), _mm_add_ps(madd(zp, r2, a), r3), _mm_add_ps(madd(zn, r2, b), r3), _mm_add_ps(madd(zn, r2, c), r3),
                          _mm_add_ps(madd(zn, r2, d), r3), _mm_add_ps(madd(zp, r2, c), r3), _mm_add_ps(madd(zp, r2, b), r3), _mm_add_ps(madd(zp, r2, d), r3) };
    const __m128 mn = _mm_min_ps(_mm_min_ps(_mm_min_ps(p[0], p[1]), _mm_min_ps(p[2], p[3])), _mm_min_ps(_mm_min_ps(p[4], p[5]), _mm_min_ps(p[6], p[7]))),
                 mx = _mm_max_ps(_mm_max_ps(_mm_max_ps(p[0], p[1]), _mm_max_ps(p[2], p[3])), _mm_max_ps(_mm_max_ps(p[4], p[5]), _mm_max_ps(p[6], p[7])));
    return v3(_mm_mul_ps(_mm_sub_ps(mx, mn), splat(half)));
}

// The normal found, from the mesh's space to the world's: through the matrix's cofactors, made unit length, turned
// around when the determinant is negative.
template <class M> V3 world_normal(uint32_t m, uint32_t determinant, const V3& n, float zero, float one)
{
    const V3 a = rd3<M>(m), b = rd3<M>(m + 16), c = rd3<M>(m + 32);
    const float xx = fma1(b.y, c.z, -(b.z * c.y)), xy = fma1(b.z, c.x, -(b.x * c.z)), xz = fma1(b.x, c.y, -(b.y * c.x));
    const float yx = fma1(c.y, a.z, -(c.z * a.y)), yy = fma1(c.z, a.x, -(c.x * a.z)), yz = fma1(c.x, a.y, -(c.y * a.x));
    const float zx = fma1(a.y, b.z, -(a.z * b.y)), zy = fma1(a.z, b.x, -(a.x * b.z)), zz = fma1(a.x, b.y, -(a.y * b.x));
    V3 v = { fma1(n.z, zx, fma1(n.x, xx, n.y * yx)), fma1(n.z, zy, fma1(n.x, xy, n.y * yy)), fma1(n.z, zz, fma1(n.x, xz, n.y * yz)) };
    const float half = d3_rf<M>(kConst + 0x1C), tiny = d3_rf<M>(kConst + 8);
    const float len = fma1(v.z, v.z, fma1(v.x, v.x, v.y * v.y));
    const double r = 1.0 / sqrt((double)len);
    float p = (float)((double)len * r), q = (float)((double)half * r);
    p = (float)-fma((double)p, r, -(double)one);
    float g = (float)fma((double)p, (double)q, r);
    p = len * g, q = half * g;
    p = -fma1(p, g, -one);
    g = fma1(p, q, g);
    p = len * g, q = half * g;
    p = -fma1(p, g, -one);
    g = fma1(p, q, g);
    const bool small = (double)tiny - (double)len >= 0.0, same_way = (double)d3_rf<M>(determinant) - (double)zero >= 0.0;
    float* f[3] = { &v.x, &v.y, &v.z };
    for (float* k : f) {
        const float u = small ? zero : *k * g;
        *k = same_way ? u : -u;
    }
    return v;
}
#endif

// False: the lifted code must do it.
template <class M> bool line_check(ppu_context* ctx)
{
#if D3_AVX2
    const uint32_t self = (uint32_t)ctx->gpr[3], result = (uint32_t)ctx->gpr[4], end = (uint32_t)ctx->gpr[5], start = (uint32_t)ctx->gpr[6];
    const uint32_t extent = (uint32_t)ctx->gpr[7], flags = (uint32_t)ctx->gpr[8], lod = (uint32_t)ctx->gpr[9];
    const uint32_t mesh = M::r32(self + kMesh);
    if (!mesh) {
        ctx->gpr[3] = 1;
        return true;
    }
    const float zero = d3_rf<M>(kConst), one = d3_rf<M>(kConst + 4);
    const bool line = d3_rf<M>(extent) == zero && d3_rf<M>(extent + 4) == zero && d3_rf<M>(extent + 8) == zero;
    const bool simple = M::r32(mesh + kSimpleBox) && !line ? true : M::r32(mesh + kSimpleLine) && line;
    if (simple && M::r32(self + kOwner) && !(flags & 0x100) && !(flags & 0x20000)) return false;
    const uint32_t vt = M::r32(self);
    if (M::r32(M::r32(vt + 0x1FC)) != kReturnsZero) return false;
    if (!M::r32(mesh + kMeshTree + 4)) {
        M::w32(result + 0x20, 0x3F800000);
        ctx->gpr[3] = 1;
        return true;
    }
    if (M::r32(M::r32(vt + 0x204)) != kGivesLocalToWorld) return false;

    // the query, in the mesh's space
    const uint32_t matrix = (self + kLocalToWorld) & ~15u;
    Inverse inverse;
    inverse.make(four<M>(matrix), four<M>(matrix + 16), four<M>(matrix + 32), four<M>(matrix + 48));
    const V3 s = rd3<M>(start), e = rd3<M>(end);
    const __m128 k = inverse.scale(d3_rf<M>(kConstQuery)), z = _mm_setzero_ps(), m = splat(-0.0f);
    HostCheck<M> c;
    {
        const __m128 r0 = madd(inverse.r0, k, z), r1 = madd(inverse.r1, k, z), r2 = madd(inverse.r2, k, z), r3 = madd(inverse.r3, k, z);
        const __m128 s4 = _mm_add_ps(madd(splat(s.z), r2, madd(splat(s.x), r0, madd(splat(s.y), r1, m))), r3);
        const __m128 e4 = madd(splat(e.y), r1, madd(splat(e.z), r2, madd(splat(e.x), r0, r3)));
        const __m128 d4 = _mm_sub_ps(e4, s4), two = splat(d3_rf<M>(kConstQuery + 4));
        __m128 i4 = _mm_div_ps(splat(1.0f), d4);
        for (int i = 0; i < 3; i++) i4 = madd(i4, nmsub(i4, d4, two), m);
        i4 = _mm_blendv_ps(i4, splat(NAN), _mm_cmp_ps(d4, z, _CMP_EQ_OQ));      // (the original's constant there is a NaN too)
        c.start_ = s4, c.dir_ = d4, c.inv_ = i4;
        c.s = v3(s4), c.e = v3(e4);
    }
    c.stop = (flags & kStopAtAnyHit) != 0;
    c.triangle_data = mesh + kMeshTriangles;
    c.component = self, c.mesh_ = mesh, c.lod = lod;
    c.vb = M::r32(M::r32(mesh + kLods) + lod * 4) + 48;
    c.time_ = 3.40282347e38f;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x100;
    c.at = (uint32_t)sp - 0x90;
    const V3 d = v3(c.dir_), inv = v3(c.inv_);
    const uint32_t tree = mesh + kMeshTree;
    int hit = 0;
    if (line) {
        c.grow_ = splat(0.1f);
        if (line_meets<M>(mesh, c.s, d, inv)) {
            LineWalk<M, HostCheck<M>> w(ctx, c);
            hit = w.run(tree, M::r32(mesh + kMeshTree), 0, 0, (int32_t)M::r32(mesh + kMeshCount), [&] { return six<M>(mesh + kMeshBox); });
        }
    } else {
        const float one2 = d3_rf<M>(kConstBox), half = d3_rf<M>(kConstBox + 4);
        const __m128 k2 = inverse.scale(one2);
        const __m128 r0 = madd(inverse.r0, k2, z), r1 = madd(inverse.r1, k2, z), r2 = madd(inverse.r2, k2, z), r3 = madd(inverse.r3, k2, z);
        c.ext = rd3<M>(extent);
        c.local = local_extent(r0, r1, r2, r3, c.ext, half);
        if (box_meets<M>(mesh, c.s, d, inv, c.local, zero, one)) {
            for (int i = 0; i < 3; i++) {
                const V3 a = rd3<M>(kConstAxes + 12 * i);
                c.axes[i] = v3(madd(splat(a.z), r2, madd(splat(a.x), r0, madd(splat(a.y), r1, m))));
            }
            BoxWalk<M, HostCheck<M>> w(ctx, c);
            hit = w.run(tree, M::r32(mesh + kMeshTree), 0, 0, (int32_t)M::r32(mesh + kMeshCount), [&] { return six<M>(mesh + kMeshBox); });
        }
    }
    ctx->gpr[1] = sp;
    auto not_here = [&] {
        ctx->gpr[3] = self, ctx->gpr[4] = result, ctx->gpr[5] = end, ctx->gpr[6] = start, ctx->gpr[7] = extent, ctx->gpr[8] = flags, ctx->gpr[9] = lod;
        return false;
    };
    if (hit < 0) return not_here();
    if (!hit) {
        M::w32(result + 0x20, 0x3F800000);
        ctx->gpr[3] = 1;
        return true;
    }
    // the result, as the caller gets it
    const V3 n = world_normal<M>(matrix, self + kDeterminant, c.normal, zero, one);
    float t = c.time_;
    const V3 dw = { e.x - s.x, e.y - s.y, e.z - s.z };
    if (!(flags & 0x80000)) {
        // pulled back along the path, by 0.1 and at most by a part of the path
        const float len = (float)sqrt((double)fma1(dw.z, dw.z, fma1(dw.x, dw.x, dw.y * dw.y)));
        const float tenth = d3_rf<M>(kConst + 0x18), a = d3_rf<M>(kConst + 0x20) / len, b = tenth / len;
        const float most = (double)tenth - (double)a >= 0.0 ? a : tenth;
        t = t - ((double)tenth - (double)b >= 0.0 ? most : b);
    }
    const float capped = (double)t - (double)one >= 0.0 ? one : t;
    t = (double)t - (double)zero >= 0.0 ? capped : zero;
    const V3 at = { fma1(dw.x, t, s.x), fma1(dw.y, t, s.y), fma1(dw.z, t, s.z) };
    const float sum = n.x + n.y + n.z + t + at.x + at.y + at.z;
    if (sum != sum) return not_here();          // "not a number" has its own rules there
    M::w32(result, 0);
    M::w32(result + 4, M::r32(self + kOwner));
    d3_wf<M>(result + 8, at.x);
    d3_wf<M>(result + 12, at.y);
    d3_wf<M>(result + 16, at.z);
    d3_wf<M>(result + 0x14, n.x);
    d3_wf<M>(result + 0x18, n.y);
    d3_wf<M>(result + 0x1C, n.z);
    d3_wf<M>(result + 0x20, t);
    M::w32(result + kItem, 0);
    M::w32(result + kMaterial, c.material);
    M::w32(result + kPhysMaterial, c.phys);
    M::w32(result + 0x30, self);
    for (uint32_t i = 0x34; i < 0x44; i += 4) M::w32(result + i, 0);
    M::w32(result + 0x44, 0xFFFFFFFFu);
    M::w32(result + 0x48, 0);
    ctx->gpr[3] = 0;
    return true;
#else
    return false;
#endif
}
}  // namespace

template <class M> void d3_StaticMeshLineCheck(ppu_context* ctx)
{
    if (line_check<M>(ctx)) return;
    if constexpr (M::overlay) dod3_ovl_call(ctx, 0x0069C870u);
    else {
        func_0069C870_lifted(ctx);
        dod3_drain(ctx);
    }
}
template void d3_StaticMeshLineCheck<MemDirect>(ppu_context*);
template void d3_StaticMeshLineCheck<MemOverlay>(ppu_context*);
