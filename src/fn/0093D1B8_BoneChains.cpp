// D3FN 0093D1B8 BoneChains ret=none unused=r3,f1,v2 depth=3
// A pawn's swinging bones (hair, skirts): each link follows the one before it, held off by spheres on the body, and then
// its control's rotation is set. With it: 0093C424 (which spheres count), 0093BB98 (where a link wants to go), 0093B808
// (out of the spheres), and the rotation of the pawn turned round, which the original did again for every link.
// The set-up of a chain (its first call, or after a change) is left to the lifted body.
#include "d3/gcm.h"
#include "d3/bone_matrix.h"
#include "d3/vec3_exact.h"
#include <math.h>
// D3ALSO 000DFB04 0093C424 0093BB98 0093B808 004CAB78 0008D928 00F38BC8 00936CBC

D3_LIFTED_DECL(0093D1B8);

namespace {
using d3v::fma1;

enum : uint32_t { kConst = 0x0093D120, kConst2 = 0x0093BB84, kConst3 = 0x003AFC70, kSin = 0x019AD65C, kZeroVec = 0x01A0C494 };
// the pawn
enum : uint32_t { kRot = 0x60, kScale = 0x8C, kMesh = 0x384, kDt = 0x51C, kMode = 0x5EC, kFlags = 0x2254, kLinks = 0x2258, kLinksNum = 0x225C,
                  kSpheres = 0x2264, kSpheresNum = 0x2268, kWinds = 0x2270, kWindsNum = 0x2274, kData = 0x2CBC };

// vmaddfp for one lane (rounded once), vnmsubfp
inline float vma(float a, float c, float b) { return __builtin_fmaf(a, c, b); }
inline float vnms(float a, float c, float b) { return -__builtin_fmaf(a, c, -b); }
inline float neg_by(uint32_t sign, float f) { uint32_t v; memcpy(&v, &f, 4); v ^= sign; memcpy(&f, &v, 4); return f; }
inline uint32_t quiet(uint32_t v) { return (v & 0x7FFFFFFFu) > 0x7F800000u ? v | 0x00400000u : v; }     // lfs, stfs
template <class M> inline uint32_t slot(uint32_t obj, uint32_t at) { return M::r32(M::r32(M::r32(obj) + at)); }

struct Trig {                                   // of the pawn's rotation; read once
    bool have = false;
    float sp, cp, sy, cy, sr, cr;
    template <class M> void get(uint32_t self)
    {
        if (have) return;
        have = true;
        const uint32_t p = M::r32(self + kRot), y = M::r32(self + kRot + 4), r = M::r32(self + kRot + 8);
        sp = d3_rf<M>(kSin + (p & 0xFFFC)), cp = d3_rf<M>(kSin + ((p + 16384) & 0xFFFC));
        sy = d3_rf<M>(kSin + (y & 0xFFFC)), cy = d3_rf<M>(kSin + ((y + 16384) & 0xFFFC));
        sr = d3_rf<M>(kSin + (r & 0xFFFC)), cr = d3_rf<M>(kSin + ((r + 16384) & 0xFFFC));
    }
};

struct Sphere { float radius, x, y, z; bool have; };
enum { kCached = 48 };

struct State {
    Trig trig;
    Sphere sphere[kCached];
    uint64_t frame;             // the original's r1
};

// the direction (x, y, 0) to unit length, by atan2 and the two of sine and cosine
template <class M> void unit_2d(ppu_context* ctx, uint64_t r1, float& x, float& y)
{
    ctx->gpr[1] = r1;
    ctx->fpr[1] = y;
    ctx->fpr[2] = x;
    D3_CALL(M, ctx, 00A8B0E4);
    const double angle = ctx->fpr[1];
    ctx->gpr[4] = 1;
    D3_CALL(M, ctx, 00A8BAF4);
    x = (float)ctx->fpr[1];
    ctx->fpr[1] = angle;
    ctx->gpr[4] = 0;
    D3_CALL(M, ctx, 00A8BAF4);
    y = (float)ctx->fpr[1];
}

// 1 / sqrt(m): three steps from the estimate, as in FVector::SafeNormal
inline float rsqrt3(float m, float half, float one)
{
    const double e = 1.0 / sqrt((double)m);
    float a = (float)((double)m * e), b = (float)((double)half * e);
    a = (float)-__builtin_fma((double)a, e, -(double)one);
    float g = (float)__builtin_fma((double)a, (double)b, e);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    g = fma1(a, b, g);
    a = m * g, b = half * g;
    a = -fma1(a, g, -one);
    return fma1(a, b, g);
}

// ---- 0093C424: how much each sphere counts in the pawn's present animation ----
template <class M> void sphere_weights(ppu_context* ctx, State& s, uint32_t self)
{
    if (!M::r32(self + kMode)) return;
    if ((int32_t)M::r32(M::r32(self + kData) + 0x4C) <= 0) return;
    for (int32_t i = 0; i < (int32_t)M::r32(self + kSpheresNum); i++) {
        const uint32_t at = M::r32(self + kSpheres) + (uint32_t)i * 36;
        M::w32(at + 0x10, quiet(M::r32(at + 0x14)));
    }
    ctx->gpr[1] = s.frame - 0xB0;
    for (int32_t i = 0;; i++) {
        uint32_t data = M::r32(self + kData);
        if (i >= (int32_t)M::r32(data + 0x4C)) break;
        const uint32_t o = (uint32_t)i * 28;
        const uint32_t rec = M::r32(data + 0x48) + o;
        if (M::r32(rec) != M::r32(M::r32(self + kMode) + 0x114)) continue;
        const int32_t from = (int32_t)M::r32(rec + 4);
        if (from >= 0) {
            const float f = (float)from;
            ctx->gpr[3] = self;
            d3_icall<M>(ctx, slot<M>(self, 0x5BC));
            if ((double)f > ctx->fpr[1]) continue;
            ctx->gpr[3] = self;
            d3_icall<M>(ctx, slot<M>(self, 0x5BC));
            data = M::r32(self + kData);
            if (ctx->fpr[1] > (double)(float)(int32_t)M::r32(M::r32(data + 0x48) + o + 8)) continue;
        }
        for (int32_t j = 0; j < (int32_t)M::r32(self + kSpheresNum); j++) {
            const uint32_t r = M::r32(data + 0x48) + o, n = M::r32(r + 0x14);
            if ((int32_t)n > 0) {
                uint32_t p = M::r32(r + 0x10);
                const uint32_t end = p + n * 8;
                const uint32_t sp = M::r32(self + kSpheres) + (uint32_t)j * 36;
                bool found = false;
                if (p < end) {
                    const uint64_t name = M::r64(sp + 4);
                    for (; p < end && !found; p += 8) found = M::r64(p) == name;
                }
                if (!found) continue;
            }
            const uint32_t sp = M::r32(self + kSpheres) + (uint32_t)j * 36;
            const uint32_t v = quiet(M::r32(r + 0xC));
            data = M::r32(self + kData);
            M::w32(sp + 0x10, v);
        }
    }
    ctx->gpr[1] = s.frame;
}

// ---- 0093BB98: the step a link takes on its own ----
template <class M> inline V4 row_times(V4 r, const V4 (&p)[4], V4 nz)
{
    V4 v = v4_madd(V4_SPLAT(r, 0), p[0], nz);
    v = v4_madd(V4_SPLAT(r, 1), p[1], v);
    v = v4_madd(V4_SPLAT(r, 2), p[2], v);
    return v4_madd(V4_SPLAT(r, 3), p[3], v);
}

template <class M> void link_step(ppu_context* ctx, State& s, uint32_t self, float x, float y, float z, uint32_t e, uint32_t prev, uint32_t tab,
                                  float (&out)[3])
{
    const float keep = d3_rf<M>(tab + 8), k = d3_rf<M>(tab + 4), dt = d3_rf<M>(self + kDt);
    const uint32_t mode = M::r32(self + kMode);
    float vx = 0, vy = 0, vz = 0;
    if (keep > 0.0f) {
        vx = d3_rf<M>(e + 0xF0) * keep;
        vy = d3_rf<M>(e + 0xF4) * keep;
        vz = d3_rf<M>(e + 0xF8) * keep;
    }
    const V4 nz = v4_ld<M>(0x01A57100);
    const V4 p[4] = { v4_ld<M>(prev + 0xB0), v4_ld<M>(prev + 0xC0), v4_ld<M>(prev + 0xD0), v4_ld<M>(prev + 0xE0) };
    V4 w = {};
    for (int i = 0; i < 4; i++) {
        w = v4_fix(row_times<M>(v4_ld<M>(e + 0x10 + i * 16), p, nz));
        const V4b b = v4_swap((V4b)w);
        M::wr((e + 0xB0 + i * 16) & ~3u, &b, 16);
    }
    float dx = vx, dy = vy, dz = vz;
    if (k > 0.0f) {
        dx = vma(w[0] - x, k, vx);
        dy = vma(w[1] - y, k, vy);
        dz = vma(w[2] - z, k, vz);
    }
    uint32_t data = 0;
    if (mode) data = M::r32(self + kData);
    if (mode && data) {
        float ax = 0, ay = 0, az = 0;
        const float zero = d3_rf<M>(kConst2);
        for (int32_t i = 0; i < (int32_t)M::r32(self + kWindsNum); i++) {
            uint32_t list = M::r32(self + kWinds);
            const uint32_t oi = (uint32_t)i * 16, od = (uint32_t)i * 40;
            if (const uint32_t n = M::r32(list + oi + 8)) {     // only for these bones
                uint32_t q = M::r32(list + oi + 4);
                const uint32_t end = q + (n << 2);
                bool found = false;
                if (q < end) {
                    const uint32_t bone = M::r32(e + 4);
                    for (; q < end && !found; q += 4) found = M::r32(q) == bone;
                }
                if (!found) continue;
            }
            uint32_t rec = M::r32(data + 0x54) + od;
            bool full = false;
            if (M::r32(rec) == M::r32(M::r32(self + kMode) + 0x114)) {
                const bool always = (int32_t)M::r32(rec + 4) < 0;
                ctx->gpr[1] = s.frame - 0x140;
                ctx->gpr[3] = self;
                d3_icall<M>(ctx, slot<M>(self, 0x5BC));
                ctx->gpr[1] = s.frame;
                const double t = ctx->fpr[1];
                const int32_t it = t != t ? INT32_MIN : t >= 2147483647.0 ? INT32_MAX : t <= -2147483648.0 ? INT32_MIN : (int32_t)t;
                data = M::r32(self + kData);
                list = M::r32(self + kWinds);
                rec = M::r32(data + 0x54) + od;
                full = ((int32_t)M::r32(rec + 4) <= it && it <= (int32_t)M::r32(rec + 8)) || always;
            }
            if (full) M::w32(list + oi, 0x3F800000u);
            else {
                const float f = d3_rf<M>(list + oi) * d3_rf<M>(rec + 0x18);
                d3_wf<M>(list + oi, f);
                if (!(f >= zero)) M::w32(list + oi, 0);
            }
            data = M::r32(self + kData);
            rec = M::r32(data + 0x54) + od;
            const float weight = d3_rf<M>(M::r32(self + kWinds) + oi);
            ax = vma(d3_rf<M>(rec + 12), weight, ax);
            ay = vma(d3_rf<M>(rec + 16), weight, ay);
            az = vma(d3_rf<M>(rec + 20), weight, az);
        }
        s.trig.get<M>(self);
        const Trig& t = s.trig;
        const uint32_t sign = M::r32(kConst2 + 4);
        const float crsp = t.cr * t.sp, cpsr = t.cp * t.sr, srsy = t.sr * t.sy, spsr = t.sp * t.sr;
        float wx = vma(ax, t.cp * t.cy, d3_rf<M>(kZeroVec)), wy = vma(ax, t.cp * t.sy, d3_rf<M>(kZeroVec + 4));
        float wz = vma(ax, t.sp, neg_by(sign, cpsr * ay));
        wx = vma(az, neg_by(sign, vma(crsp, t.cy, srsy)), wx);
        wy = vma(az, neg_by(sign, vnms(t.cy, t.sr, crsp * t.sy)), wy);
        wz = vma(az, t.cp * t.cr, wz);
        wx = vma(ay, neg_by(sign, vnms(spsr, t.cy, t.cr * t.sy)), wx);
        wy = vma(ay, vma(spsr, t.sy, t.cr * t.cy), wy);
        wz = wz + d3_rf<M>(kZeroVec + 8);
        dx = vma(wx, dt, dx);
        dy = vma(wy, dt, dy);
        dz = vma(wz, dt, dz);
    }
    float fall = d3_rf<M>(tab), limit = d3_rf<M>(tab + 12);
    if (mode && data) {
        const uint32_t m = M::r32(M::r32(self + kMode) + 0x114);
        if (m == 8 || m == 10) {
            const float h = d3_rf<M>(self + 0x5C) - d3_rf<M>(self + 0x1178);
            if (!(h >= d3_rf<M>(kConst2 + 8))) {
                const float f = d3_rf<M>(data + 96);
                fall *= f, limit *= f;
            }
        }
        if (M::r32(self + 0x7E0) >> 30 & 1) {
            const float f = d3_rf<M>(data + 100);
            fall *= f, limit *= f;
        }
    }
    dz = vnms(fall, dt, dz);
    const float low = neg_by(M::r32(kConst2 + 4), limit);
    if (low > dz) dz = low;
    const float scale = d3_rf<M>(self + kScale);
    if (scale == d3_rf<M>(kConst2 + 12)) {
        out[0] = dx, out[1] = dy, out[2] = dz;
    } else {
        out[0] = scale * dx, out[1] = scale * dy, out[2] = scale * dz;
    }
}

// ---- 0093B808: a point put outside the spheres ----
// the place of a bone (the last row of 004CAB78's matrix)
template <class M> inline V4 bone_place(uint32_t mesh, uint32_t bone)
{
    const uint32_t atom = d3bone::atom_at<M>(mesh, bone);
    if (!atom) return v4_ld<M>(0x01A0C4F0);
    const V4 t = v4_sel(v4_ld<M>(atom + 16), v4_ld<M>(0x015FBED0), (V4u)v4_ld<M>(0x01A57110));
    V4 r = v4_madd(V4_SPLAT(t, 0), v4_ld<M>(mesh + 0x90), v4_ld<M>(0x01A57100));
    r = v4_madd(V4_SPLAT(t, 1), v4_ld<M>(mesh + 0xA0), r);
    r = v4_madd(V4_SPLAT(t, 2), v4_ld<M>(mesh + 0xB0), r);
    return v4_fix(v4_madd(V4_SPLAT(t, 3), v4_ld<M>(mesh + 0xC0), r));
}

template <class M> void sphere_place(State& s, uint32_t self, uint32_t at, Sphere& o)
{
    const V4 place = bone_place<M>(M::r32(self + kMesh), M::r32(at));
    s.trig.get<M>(self);
    const Trig& t = s.trig;
    const float ox = d3_rf<M>(at + 0x18), oy = d3_rf<M>(at + 0x1C), oz = d3_rf<M>(at + 0x20);
    const float crsp = t.cr * t.sp, spsr = t.sp * t.sr;
    float y = fma1(ox, t.cp * t.sy, d3_rf<M>(kZeroVec + 4));
    float x = fma1(ox, t.cp * t.cy, d3_rf<M>(kZeroVec));
    float z = fma1(ox, t.sp, -((t.cp * t.sr) * oy));
    y = fma1(oz, fma1(t.cy, t.sr, -(crsp * t.sy)), y);
    x = fma1(oz, -fma1(crsp, t.cy, t.sr * t.sy), x);
    y = fma1(oy, fma1(spsr, t.sy, t.cr * t.cy), y);
    x = fma1(oy, fma1(spsr, t.cy, -(t.cr * t.sy)), x);
    z = fma1(oz, t.cp * t.cr, z);
    z = z + d3_rf<M>(kZeroVec + 8);
    o.x = place[0] + x;
    o.y = place[1] + y;
    o.z = place[2] + z;
}

template <class M> void out_of_spheres(ppu_context* ctx, State& s, uint32_t self, float radius, float (&p)[3])
{
    if ((int32_t)M::r32(self + kSpheresNum) <= 0) return;
    const float zero = d3_rf<M>(kConst3), tiny = d3_rf<M>(kConst3 + 4), half = d3_rf<M>(kConst3 + 8), one = d3_rf<M>(kConst3 + 12);
    for (int32_t i = 0; i < (int32_t)M::r32(self + kSpheresNum); i++) {
        Sphere once, &o = i < kCached ? s.sphere[i] : once;
        if (i >= kCached || !o.have) {
            const uint32_t at = M::r32(self + kSpheres) + (uint32_t)i * 36;
            o.have = true;
            o.radius = d3_rf<M>(at + 0xC) * d3_rf<M>(at + 0x10);
            if (!(o.radius <= zero)) sphere_place<M>(s, self, at, o);
        }
        if (o.radius <= zero) continue;
        const float r = o.radius + radius;
        float dy = p[1] - o.y, dx = p[0] - o.x, dz = p[2] - o.z;
        const float d2 = fma1(dz, dz, fma1(dx, dx, dy * dy));
        if (r * r <= d2) continue;
        if (!(d2 <= tiny)) {
            if (dz == zero) unit_2d<M>(ctx, s.frame - 0x180, dx, dy);
            else {
                const float g = rsqrt3(d2, half, one);
                dx *= g, dy *= g, dz *= g;
            }
        }
        p[0] = fma1(dx, r, o.x);
        p[1] = fma1(dy, r, o.y);
        p[2] = fma1(dz, r, o.z);
    }
    ctx->gpr[1] = s.frame;
}

// ---- the pawn's rotation turned round (00F38BC8 and the inverse), four rows ----
inline V4 swap_pairs(V4 a) { return V4_SHUF(a, a, 1, 0, 3, 2); }
inline V4 backwards(V4 a) { return V4_SHUF(a, a, 3, 2, 1, 0); }
inline V4 halves(V4 a) { return V4_SHUF(a, a, 2, 3, 0, 1); }

template <class M> void inverse(State& s, uint32_t self, float one, V4 (&out)[4])
{
    s.trig.get<M>(self);
    const Trig& t = s.trig;
    const float crsp = t.cr * t.sp, spsr = t.sp * t.sr;
    const V4 m0 = { t.cp * t.cy, t.cp * t.sy, t.sp, 0.0f };
    const V4 m1 = { fma1(spsr, t.cy, -(t.cr * t.sy)), fma1(spsr, t.sy, t.cr * t.cy), -(t.cp * t.sr), 0.0f };
    const V4 m2 = { -fma1(crsp, t.cy, t.sr * t.sy), fma1(t.cy, t.sr, -(crsp * t.sy)), t.cp * t.cr, 0.0f };
    const V4 m3 = { d3_rf<M>(kZeroVec), d3_rf<M>(kZeroVec + 4), d3_rf<M>(kZeroVec + 8), 1.0f };
    const V4 z = { 0, 0, 0, 0 };
    V4 v6 = V4_SHUF(m0, m1, 0, 4, 2, 6), v2 = V4_SHUF(m0, m1, 1, 5, 3, 7), v7 = V4_SHUF(m2, m3, 0, 4, 2, 6), v3 = V4_SHUF(m2, m3, 1, 5, 3, 7);
    V4 v5 = V4_SHUF(v6, v7, 2, 3, 6, 7), v8 = V4_SHUF(v3, v2, 2, 3, 6, 7);
    v2 = V4_SHUF(v3, v2, 0, 1, 4, 5);
    v6 = V4_SHUF(v6, v7, 0, 1, 4, 5);
    v3 = v4_madd(v5, v8, z);
    V4 v9 = v4_madd(v2, v5, z), v1 = v4_madd(v6, v2, z);
    v5 = halves(v5);
    V4 v10 = v4_madd(halves(v2), v8, z);
    V4 v11 = swap_pairs(v3);
    v3 = backwards(v3);
    V4 v13 = swap_pairs(v9);
    V4 v12 = v4_nmsub(v2, v11, z);
    v9 = backwards(v9);
    v11 = v4_nmsub(v6, v11, z);
    v7 = v4_madd(v2, v3, v12);
    v12 = swap_pairs(v10);
    v10 = backwards(v10);
    v3 = v4_madd(v6, v3, v11);
    v11 = v4_madd(v6, v8, z);
    V4 v0 = v4_madd(v6, v12, z);
    v7 = v4_madd(v8, v13, v7);
    v3 = halves(v3);
    v0 = v4_nmsub(v6, v10, v0);
    v7 = v4_nmsub(v8, v9, v7);
    v7 = v4_madd(v5, v12, v7);
    v12 = v4_madd(v6, v13, z);
    v13 = swap_pairs(v11);
    v3 = v4_nmsub(v5, v13, v3);
    v7 = v4_nmsub(v5, v10, v7);
    v9 = v4_nmsub(v6, v9, v12);
    v12 = v4_madd(v6, v5, z);
    v10 = backwards(v11);
    v11 = halves(v0);
    v0 = swap_pairs(v1);
    v1 = backwards(v1);
    v3 = v4_madd(v5, v10, v3);
    v11 = v4_nmsub(v8, v0, v11);
    v6 = v4_madd(v6, v7, z);
    v9 = halves(v9);
    const V4 v14 = swap_pairs(v12);
    v12 = backwards(v12);
    v9 = v4_madd(v5, v0, v9);
    v3 = v4_madd(v8, v14, v3);
    v11 = v4_madd(v8, v1, v11);
    const float det = (v6[0] + v6[1]) + (v6[2] + v6[3]);
    v5 = v4_nmsub(v5, v1, v9);
    v3 = v4_nmsub(v8, v12, v3);
    v8 = v4_madd(v2, v13, v11);
    v5 = v4_nmsub(v2, v14, v5);
    v8 = v4_nmsub(v2, v10, v8);
    v2 = v4_madd(v2, v12, v5);
    const float est = 1.0f / det, better = vma(vnms(det, est, one), est, est);
    const V4 g = v4_splat(better == better ? better : est);
    out[0] = v4_madd(v3, g, z);
    out[1] = v4_madd(v7, g, z);
    out[2] = v4_madd(v8, g, z);
    out[3] = v4_madd(v2, g, z);
}
}  // namespace

template <class M> void d3_BoneChains(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!M::r32(self + kData)) return;
    const uint32_t flags = M::r32(self + kFlags);
    if (!(flags >> 31) || (flags >> 29 & 1)) return D3_LIFTED(M, ctx, 0093D1B8);
    if ((int32_t)M::r32(self + kLinksNum) <= 0) return;
    static const uint8_t want[96] = {
        0, 1, 2, 3, 16, 17, 18, 19, 8, 9, 10, 11, 24, 25, 26, 27,  4, 5, 6, 7, 20, 21, 22, 23, 12, 13, 14, 15, 28, 29, 30, 31,
        0, 1, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 20, 21, 22, 23,  8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28, 29, 30, 31,
        4, 5, 6, 7, 0, 1, 2, 3, 12, 13, 14, 15, 8, 9, 10, 11,  12, 13, 14, 15, 8, 9, 10, 11, 4, 5, 6, 7, 0, 1, 2, 3 };
    uint8_t perms[96];                                  // the shuffles of the inverse
    M::rd(kConst + 48, perms, 96);
    if (memcmp(perms, want, 96)) return D3_LIFTED(M, ctx, 0093D1B8);

    State s;
    const uint64_t sp = ctx->gpr[1];
    s.frame = sp - 0x320;
    for (Sphere& o : s.sphere) o.have = false;
    ctx->gpr[1] = s.frame;
    const uint32_t frame = (uint32_t)s.frame;
    const float one = d3_rf<M>(kConst + 4);

    sphere_weights<M>(ctx, s, self);
    M::w32(frame + 0x154, 0);                           // event (out weapon): ask the script for it
    M::w32(frame + 0x150, M::r32(self + 0x1054));
    ctx->gpr[3] = self;
    ctx->gpr[4] = (uint64_t)M::r32(0x01A82E58) << 32 | M::r32(0x01A82E5C);
    ctx->gpr[5] = 0;
    D3_CALL(M, ctx, 000C8ED4);
    ctx->gpr[4] = ctx->gpr[3];
    ctx->gpr[3] = self;
    ctx->gpr[5] = frame + 0x150;
    ctx->gpr[6] = 0;
    d3_icall<M>(ctx, slot<M>(self, 0x100));
    const uint32_t weapon = M::r32(frame + 0x154);

    int32_t n;
    for (int32_t i = 0; i < (n = (int32_t)M::r32(self + kLinksNum)); i++) {
        const uint32_t e = M::r32(self + kLinks) + (uint32_t)i * 256, ef = M::r32(e);
        uint32_t mesh;
        if (ef >> 29 & 1) {
            if (!weapon) continue;
            mesh = M::r32(weapon + 0x294);
            if (!mesh) continue;
            uint32_t cls = M::r32(0x0199B05C);
            if (!cls) {
                ctx->gpr[3] = 0x01634960;
                D3_CALL(M, ctx, 004BFCB8);
                M::w32(0x0199B05C, (uint32_t)ctx->gpr[3]);
                D3_CALL(M, ctx, 004BFC0C);
                cls = M::r32(0x0199B05C);
            }
            bool is = !cls;
            for (uint32_t c = is ? 0 : M::r32(mesh + 0x34); c && !is; c = M::r32(c + 0x40)) is = c == cls;
            if (!is) continue;
        } else {
            mesh = M::r32(self + kMesh);
            if (!mesh) continue;
        }
        if (!M::r32(e + 0x54)) continue;
        const uint32_t bone = M::r32(e + 4);
        if (ef >> 31) {                                 // the first of a chain goes where its bone is
            ctx->gpr[3] = frame + 0xD0;
            ctx->gpr[4] = mesh;
            ctx->gpr[5] = bone;
            D3_CALL(M, ctx, 004CAB78);
            uint8_t b[64];
            M::rd((frame + 0xD0) & ~15u, b, 64);
            M::wr((e + 0x70) & ~15u, b, 64);
            M::wr((e + 0xB0) & ~15u, b, 64);
            continue;
        }
        const float x = d3_rf<M>(e + 0xA0), y = d3_rf<M>(e + 0xA4), z = d3_rf<M>(e + 0xA8);
        const uint32_t prev = e - 256;
        const uint32_t tab = M::r32(M::r32(M::r32(self + 0x460) + 0x3F4) + 0x140) + M::r8(M::r32(prev + 0x54) + 0xCC) * 20u;
        float step[3];
        link_step<M>(ctx, s, self, x, y, z, e, prev, tab, step);
        const float px = d3_rf<M>(prev + 0xA0), py = d3_rf<M>(prev + 0xA4), pz = d3_rf<M>(prev + 0xA8);
        float dy = (y + step[1]) - py, dx = (x + step[0]) - px, dz = (z + step[2]) - pz;
        const float d2 = fma1(dz, dz, fma1(dx, dx, dy * dy));
        if (!(d2 <= d3_rf<M>(kConst + 0x18))) {
            if (dz == d3_rf<M>(kConst + 8)) {
                unit_2d<M>(ctx, s.frame, dx, dy);
            } else {
                const float g = rsqrt3(d2, d3_rf<M>(kConst + 0x1C), one);
                dx *= g, dy *= g, dz *= g;
            }
        }
        const float length = d3_rf<M>(e + 0x50);
        float p[3] = { fma1(dx, length, px), fma1(dy, length, py), fma1(dz, length, pz) };
        out_of_spheres<M>(ctx, s, self, d3_rf<M>(e + 0x60), p);
        ctx->gpr[3] = frame + 0x90;
        ctx->gpr[4] = mesh;
        ctx->gpr[5] = bone;
        D3_CALL(M, ctx, 004CAB78);
        uint8_t b[64];
        M::rd((frame + 0x90) & ~15u, b, 64);
        M::wr((e + 0x70) & ~15u, b, 64);
        for (int k = 0; k < 3; k++) {
            if (p[k] != p[k]) p[k] = __builtin_nanf("");      // the console's own NaN is positive
            d3_wf<M>(e + 0xA0 + k * 4, p[k]);
        }
        const float v[3] = { p[0] - x, p[1] - y, p[2] - z }, least = d3_rf<M>(kConst + 0x20);
        for (int k = 0; k < 3; k++)
            if (fabsf(v[k]) >= least) d3_wf<M>(e + 0xF0 + k * 4, v[k]);
            else M::w32(e + 0xF0 + k * 4, 0);
    }

    V4 inv[4];
    bool have = false;
    const float tiny = d3_rf<M>(kConst + 24), half = d3_rf<M>(kConst + 28);
    const uint32_t sign = M::r32(kConst + 144);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t o = (uint32_t)i * 256, e = M::r32(self + kLinks) + o;
        if (M::r32(e) >> 30 & 1) continue;              // the last of a chain
        if (!M::r32(e + 0x54)) continue;
        const float x = d3_rf<M>(e + 256 + 0xA0) - d3_rf<M>(e + 0xA0), y = d3_rf<M>(e + 256 + 0xA4) - d3_rf<M>(e + 0xA4),
                    z = d3_rf<M>(e + 256 + 0xA8) - d3_rf<M>(e + 0xA8);
        if (!have) {
            have = true;
            inverse<M>(s, self, one, inv);
        }
        float Y = vma(z, inv[2][1], vma(x, inv[1][1], y * inv[0][1])) + inv[3][1];
        float X = vma(z, inv[2][0], vma(x, inv[1][0], y * inv[0][0])) + inv[3][0];
        float Z = vma(z, inv[2][2], vma(x, inv[1][2], y * inv[0][2])) + inv[3][2];
        const float m = vma(Z, Z, vma(X, X, Y * Y));
        if (m > tiny) {
            if (Z == 0.0f) {
                d3_wf<M>(frame + 0x178, X);
                unit_2d<M>(ctx, s.frame, X, Y);
            } else {
                float g = 1.0f / sqrtf(m);
                g = vma(vnms(m * g, g, one), half * g, g);
                g = vma(vnms(m * g, g, one), half * g, g);
                g = vma(vnms(m * g, g, one), half * g, g);
                X *= g, Y *= g, Z *= g;
            }
        }
        d3_wf<M>(frame + 0x178, neg_by(sign, Z));
        d3_wf<M>(frame + 0x17C, neg_by(sign, X));
        d3_wf<M>(frame + 0x180, Y);
        ctx->gpr[3] = frame + 0x184;
        ctx->gpr[4] = frame + 0x178;
        D3_CALL(M, ctx, 0008D928);                      // a direction as a rotation
        const uint32_t at = M::r32(self + kLinks) + o;
        const uint32_t control = M::r32(at + 0x54);
        const uint32_t pitch = M::r32(at + 0x64) - M::r32(frame + 0x184), yaw = M::r32(self + 0x64) + M::r32(at + 0x68),
                       roll = M::r32(at + 0x6C) + M::r32(frame + 0x188);
        M::w32(control + 0x9C, M::r32(control + 0x9C) | 0x40000000u);
        M::w32(control + 0xB8, (uint32_t)(int32_t)(int16_t)pitch);
        M::w32(control + 0xBC, (uint32_t)(int32_t)(int16_t)yaw);
        M::w32(control + 0xC0, (uint32_t)(int32_t)(int16_t)roll);
        n = (int32_t)M::r32(self + kLinksNum);
    }
    ctx->gpr[1] = sp;
}
template void d3_BoneChains<MemDirect>(ppu_context*);
template void d3_BoneChains<MemOverlay>(ppu_context*);
