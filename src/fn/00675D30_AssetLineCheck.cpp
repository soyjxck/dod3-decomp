// D3FN 00675D30 AssetLineCheck ret=r3,f1 depth=4
// UPhysicsAsset::LineCheck: a moving box (r6 from, r7 to, r8 half sizes) against the bodies of an asset (r3) as a
// component (r5) holds them; r4 the result. Each body: its bone, the bone's matrix with directions of length 1, and the
// check of its shapes, 0062FCD0. Most bodies are missed by far. Those with one box are sorted out here by the same 15 axes
// as the original's (005E6F20, 0120CC40, 0120C7C0), with a margin; the others go to the original check.
//
// A miss leaves nothing behind, except for one rule: a box that slides along a side less than 0.01 away may count as
// touching it. So a body is left out only when no axis can be such a one, or when it is missed whatever touches.
// f1 is left as the original leaves it: the tolerance at 00675D10 when the scale is not uniform, else the result's time.
#include "d3/asset_bodies.h"

D3_LIFTED_DECL(00675D30);

using namespace d3box;

namespace {

struct Sweep {
    V4 from, to, size;
    float far_;                 // how big the numbers are, for the rounding
    V3 s;
    float f;                    // half the scale
};

// What the axes looked at so far say.
struct Seen {
    float in, out;              // the box surely does not come in before, surely is out after (parts of the way)
    bool touch, beyond;         // some axis may be touched; some axis keeps them apart all the way
};

// Up to four axes: where the box starts and how far it goes along each, and the sum of the half sizes.
// alive: axes the original surely looks at (it leaves out short ones); maybe: those it may look at.
inline void look(Seen& seen, V4 start, V4 way, V4 half, V4 slack, int lanes, V4u alive, V4u maybe)
{
    const V4 w = vabs(way), side = v4_sel(v4_splat(1.0f), v4_splat(-1.0f), (V4u)(way < v4_splat(0.0f)));
    const V4 gap = vabs(start) - half, ahead = v4_neg(half) - start * side, behind = half - start * side;
    const V4 near_ = v4_splat(0.0105f) + slack;
    const V4u touch = (V4u)(w < near_) & (V4u)(gap < near_) & (V4u)(gap > v4_neg(near_)) & maybe;
    const V4u beyond = (V4u)(gap > w + slack) & alive;
    if (v4_bits(touch) & lanes) seen.touch = true;
    if (v4_bits(beyond) & lanes) seen.beyond = true;
    const V4u moves = (V4u)(w > slack + slack) & alive;
    const V4 in = (ahead - slack) / (w + slack), out = (behind + slack) / (w - slack);
    const V4 i1 = v4_sel(v4_splat(-1e30f), in, moves & (V4u)(ahead > slack));
    const V4 o1 = v4_sel(v4_splat(1e30f), out, moves);
    for (int k = 0; k < 3; k++) {
        if (i1[k] > seen.in) seen.in = i1[k];
        if (o1[k] < seen.out) seen.out = o1[k];
    }
}

// Surely missed?  m: the matrix of the bone, its directions not made 1 long yet.
inline bool missed(const V4* m0, const Shape& sh, const Sweep& w, V4 nz)
{
    V4 x, y, z, g[4], a[3], c;
    turn3(m0, x, y, z);
    const V4 len = v4_madd(z, z, v4_madd(y, y, x * x)), by = v4_splat(1.0f) / v4_sqrt(len);
    if ((bits(gt(len, v4_splat(1e-6f))) & 7) != 7) return false;
    g[0] = m0[0] * V4_SPLAT(by, 0);
    g[1] = m0[1] * V4_SPLAT(by, 1);
    g[2] = m0[2] * V4_SPLAT(by, 2);
    g[3] = m0[3];
    turned(sh, g, w.s, nz, a, c);
    const V4 a0 = vabs(a[0]), a1 = vabs(a[1]), a2 = vabs(a[2]);
    if (!finite3(a[0] + a[1] + a[2] + c + sh.half) || (bits((V4)((V4u)gt(a0, v4_splat(2.0f)) | (V4u)gt(a1, v4_splat(2.0f)) | (V4u)gt(a2, v4_splat(2.0f)))) & 7)) return false;
    // start and way in the space of the box
    turn3(a, x, y, z);                                      // lane k: its direction k; x[k] = a[k].x
    const V4 ds = w.from - c, mv = w.to - w.from;
    const V4 ls = v4_madd(z, V4_SPLAT(ds, 2), v4_madd(y, V4_SPLAT(ds, 1), x * V4_SPLAT(ds, 0)));
    const V4 lw = v4_madd(z, V4_SPLAT(mv, 2), v4_madd(y, V4_SPLAT(mv, 1), x * V4_SPLAT(mv, 0)));
    const V4 ha = vabs(sh.half), all = vabs(ds) + vabs(mv) + vabs(w.size) + ha;
    const V4 slack = v4_splat(1.5e-5f * (all[0] + all[1] + all[2]) + 2e-6f * (w.far_ + __builtin_fabsf(c[0]) + __builtin_fabsf(c[1]) + __builtin_fabsf(c[2]) +
                                                                              __builtin_fabsf(m0[3][0]) + __builtin_fabsf(m0[3][1]) + __builtin_fabsf(m0[3][2])) + 1e-3f);
    const V4 ex = V4_SPLAT(w.size, 0), ey = V4_SPLAT(w.size, 1), ez = V4_SPLAT(w.size, 2);
    const V4 hx = V4_SPLAT(sh.half, 0), hy = V4_SPLAT(sh.half, 1), hz = V4_SPLAT(sh.half, 2);
    const V4u all_on = (V4u){ ~0u, ~0u, ~0u, ~0u };
    Seen seen = { -1e30f, 1e30f, false, false };
    const auto done = [&] { return seen.in > seen.out || seen.out < 0.0f; };
    // the moving box's directions n_i = (a0.i a1.i a2.i): lanes i; its own sizes along them: e_j |n_i . n_j|
    {
        const V4 st = v4_madd(a[2], V4_SPLAT(ls, 2), v4_madd(a[1], V4_SPLAT(ls, 1), a[0] * V4_SPLAT(ls, 0)));
        const V4 wy = v4_madd(a[2], V4_SPLAT(lw, 2), v4_madd(a[1], V4_SPLAT(lw, 1), a[0] * V4_SPLAT(lw, 0)));
        const V4 d0 = vabs(v4_madd(a[2], V4_SPLAT(a[2], 0), v4_madd(a[1], V4_SPLAT(a[1], 0), a[0] * V4_SPLAT(a[0], 0))));
        const V4 d1 = vabs(v4_madd(a[2], V4_SPLAT(a[2], 1), v4_madd(a[1], V4_SPLAT(a[1], 1), a[0] * V4_SPLAT(a[0], 1))));
        const V4 d2 = vabs(v4_madd(a[2], V4_SPLAT(a[2], 2), v4_madd(a[1], V4_SPLAT(a[1], 2), a[0] * V4_SPLAT(a[0], 2))));
        const V4 h = v4_madd(hz, a2, v4_madd(hy, a1, v4_madd(hx, a0, v4_madd(ez, d2, v4_madd(ey, d1, ex * d0)))));
        look(seen, st, wy, h, slack, 7, all_on, all_on);
        if (done()) return true;
    }
    // the box's own directions
    {
        const V4 h = sh.half + v4_madd(ez, vabs(z), v4_madd(ey, vabs(y), ex * vabs(x)));
        look(seen, ls, lw, h, slack, 7, all_on, all_on);
        if (done()) return true;
    }
    // across: (n_i) x (box direction j), all three i at once. n_i = (a0.i a1.i a2.i):
    //   j = 0: (0, a2, -a1)   j = 1: (-a2, 0, a0)   j = 2: (a1, -a0, 0)
    for (int j = 0; j < 3; j++) {
        const int u = j == 0 ? 1 : j == 1 ? 2 : 0, v = j == 0 ? 2 : j == 1 ? 0 : 1;       // n = a_v at place u, -a_u at place v
        const V4 nu = a[v], nv = v4_neg(a[u]);
        const V4 st = v4_madd(nu, v4_splat(ls[u]), nv * v4_splat(ls[v])), wy = v4_madd(nu, v4_splat(lw[u]), nv * v4_splat(lw[v]));
        V4 h = v4_madd(v4_splat(sh.half[u]), vabs(nu), v4_splat(sh.half[v]) * vabs(nv));
        for (int k = 0; k < 3; k++) {                   // the moving box's direction k, at places u and v
            const V4 d = vabs(v4_madd(nu, v4_splat(a[u][k]), nv * v4_splat(a[v][k])));
            h = v4_madd(k == 0 ? ex : k == 1 ? ey : ez, d, h);
        }
        const V4 len2 = v4_madd(nu, nu, nv * nv);       // the original's least is 1e-5
        look(seen, st, wy, h, slack, 7, (V4u)(len2 > v4_splat(1.2e-5f)), (V4u)(len2 > v4_splat(0.8e-5f)));
        if (done()) return true;
    }
    return !seen.touch && (seen.beyond || seen.in > 1.0f);
}

}  // namespace

template <class M> void d3_AssetLineCheck(ppu_context* ctx)
{
    const uint32_t asset = (uint32_t)ctx->gpr[3], res = (uint32_t)ctx->gpr[4], comp = (uint32_t)ctx->gpr[5];
    const uint64_t from_r = ctx->gpr[6], to_r = ctx->gpr[7], ext_r = ctx->gpr[8], how = ctx->gpr[9], sp = ctx->gpr[1];
    const uint32_t from_ea = (uint32_t)from_r, to_ea = (uint32_t)to_r, ext_ea = (uint32_t)ext_r, frame = (uint32_t)sp - 0x1E0;
    const float sc = d3_rf<M>(comp + 0x1B8);
    V3 s = { d3_rf<M>(comp + 0x1BC) * sc, d3_rf<M>(comp + 0x1C0) * sc, d3_rf<M>(comp + 0x1C4) * sc };
    if (const uint32_t owner = M::r32(comp + 0x4C)) {
        const float f = d3_rf<M>(owner + 0x6C);
        s.x *= d3_rf<M>(owner + 0x70) * f;
        s.y *= d3_rf<M>(owner + 0x74) * f;
        s.z *= d3_rf<M>(owner + 0x78) * f;
    }
    const float tol = d3_rf<M>(0x00675D10);
    if (__builtin_fabsf(s.x - s.y) >= tol || __builtin_fabsf(s.y - s.z) >= tol) {
        ctx->gpr[3] = 1;
        ctx->fpr[1] = tol;
        return;
    }
    const float zero = d3_rf<M>(0x00675D14);
    bool point = false;
    if (d3_rf<M>(ext_ea) == zero && d3_rf<M>(ext_ea + 4) == zero && d3_rf<M>(ext_ea + 8) == zero) point = true;
    M::w32(res + 0x24, 0xFFFFFFFFu);
    M::w32(res + 0x44, 0xFFFFFFFFu);
    const float one = d3_rf<M>(0x00675D18);
    M::w32(res + 0x38, 0);
    M::w32(res + 0x20, 0x3F800000u);
    M::w32(res + 0x3C, 0);
    M::w32(res + 0x30, 0);
    M::w32(res + 0x28, 0);
    M::w32(res + 0x2C, 0);
    Bones b;
    Sweep w;
    Shape sh;
    bool ready = false, sorts = false, spilled = false;
    for (int32_t i = 0; i < (int32_t)M::r32(asset + 0x40); i++) {
        const uint32_t body = M::r32(M::r32(asset + 0x3C) + (uint32_t)i * 4);
        if (!(M::r32(body + 0x8C) & (point ? 0x20000000u : 0x10000000u))) continue;
        const uint32_t hi = M::r32(body + 0x84), lo = M::r32(body + 0x88);
        const int32_t bone = b.find<M>(comp, hi, lo);
        if (bone == -1) continue;
        const uint32_t at = b.atom<M>(comp, (uint32_t)bone);
        if (!ready) {
            ready = true;
            if (!point) {
                const V3 p = d3v::rd3<M>(from_ea), q = d3v::rd3<M>(to_ea), e = d3v::rd3<M>(ext_ea);
                w.from = (V4){ p.x, p.y, p.z, 0.0f };
                w.to = (V4){ q.x, q.y, q.z, 0.0f };
                w.size = (V4){ e.x, e.y, e.z, 0.0f };
                w.s = s;
                sorts = finite3(w.from) && finite3(w.to) && finite3(w.size) && finite3((V4){ s.x, s.y, s.z, 0.0f }) && (bits((V4)(w.size < v4_splat(0.0f))) & 7) == 0 &&
                        s.x > 1e-3f && tol == 1e-4f && zero == 0.0f;
                w.far_ = __builtin_fabsf(p.x) + __builtin_fabsf(p.y) + __builtin_fabsf(p.z) + __builtin_fabsf(q.x) + __builtin_fabsf(q.y) + __builtin_fabsf(q.z);
            }
        }
        V4 m[4];
        b.matrix<M>(at, m);
        const uint32_t set = body + 0x48;
        bool tame = false;
        if (sorts && at) {
            const V4 q = v4_ld<M>(at), qq = q * q;
            const float len = (qq[0] + qq[1]) + (qq[2] + qq[3]), t = d3_rf<M>(at + 28);
            tame = len > 0.99f && len < 1.01f && t > 0.01f && t < 100.0f && t * t * t * b.det > 4e-4f && finite3(m[0]) && finite3(m[1]) && finite3(m[2]) && finite3(m[3]);
        }
        if (tame && (int32_t)M::r32(set + 0x28) <= 0 && (int32_t)M::r32(set + 4) <= 0 && (int32_t)M::r32(set + 0x10) == 1 && (int32_t)M::r32(set + 0x1C) <= 0) {
            const float tol2 = d3_rf<M>(0x0062FCC4);
            if (tol2 == 1e-4f) {
                const uint32_t e = M::r32(set + 0xC);
                w.f = s.x * d3_rf<M>(0x005E6F0C);
                sh = shape<M>(e, w.f);
                if ((bits((V4)(sh.half < v4_splat(0.0f))) & 7) == 0 && missed(m, sh, w, b.k.nz)) continue;
            }
        }
        if (!unit_directions<M>(m, 0x00675D18, 0x00675D20, 0x00675D28)) continue;
        if (!spilled) {
            spilled = true;
            for (uint32_t k = 0xD0; k < 0x118; k += 4) M::w32(frame + k, k == 0xF0 || k == 0x110 ? 0xFFFFFFFFu : 0u);
            d3_wf<M>(frame + 0xC0, s.x);
            d3_wf<M>(frame + 0xC4, s.y);
            d3_wf<M>(frame + 0xC8, s.z);
        }
        for (int k = 0; k < 4; k++) v4_st<M>(frame + 0x80 + 16 * k, v4_fix(m[k]));
        M::w32(frame + 0xEC, 0x3F800000u);
        M::w64(frame + 0x70, how);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = set;
        ctx->gpr[4] = frame + 0xCC;
        ctx->gpr[5] = frame + 0x80;
        ctx->gpr[6] = frame + 0xC0;
        ctx->gpr[7] = to_r;
        ctx->gpr[8] = from_r;
        ctx->gpr[9] = ext_r;
        ctx->gpr[10] = 0;
        D3_CALL(M, ctx, 0062FCD0);
        ctx->gpr[1] = sp;
        if (d3_rf<M>(frame + 0xEC) >= d3_rf<M>(res + 0x20)) continue;
        uint32_t words[19];
        M::rd(frame + 0xCC, words, sizeof words);
        M::wr(res, words, sizeof words);
        M::w32(res + 0x24, (uint32_t)i);
        M::w32(res + 0x38, M::r32(body + 0x84));
        M::w32(res + 0x30, comp);
        M::w32(res + 0x3C, M::r32(body + 0x88));
        M::w32(res + 0x04, M::r32(comp + 0x4C));
        if (const uint32_t instance = M::r32(comp + 0x234)) {
            ctx->gpr[1] = frame;
            ctx->gpr[3] = M::r32(M::r32(instance + 0x44) + (uint32_t)i * 4);
            D3_CALL(M, ctx, 00632CF4);
            ctx->gpr[1] = sp;
            M::w32(res + 0x2C, (uint32_t)ctx->gpr[3]);
        } else {
            uint32_t material = M::r32(M::r32(M::r32(asset + 0x3C) + (uint32_t)i * 4) + 0x90);
            M::w32(res + 0x2C, material);
            if (const uint32_t over = M::r32(comp + 0x14C)) M::w32(res + 0x2C, over);
        }
    }
    ctx->gpr[3] = d3_rf<M>(res + 0x20) < one ? 0 : 1;
    ctx->fpr[1] = d3_rf<M>(res + 0x20);
}
template void d3_AssetLineCheck<MemDirect>(ppu_context*);
template void d3_AssetLineCheck<MemOverlay>(ppu_context*);
