// D3FN 00954C18 PawnPush ret=none unused=r3,f1 depth=4
// A pawn's move is pushed away from the parts (upright cylinders) of the other pawns it would end up in. With it, from
// the same file of the game: 00954960 (does this pawn push?), 009545D8 (a part's place), 009300F8 (the sizes of the
// parts), 009547E0 (how deep two cylinders overlap), 00954490 and 00954330 (pulls of a lock-on target).
// f1: scratch of 00954960/00954490/00954330 (written out here) on their many exits; not reachable natively (Mac's liveness pass to prove unused)
#include "d3/pawn.h"
#include <math.h>
// D3ALSO 00992938 0099291C 000C4800 0092230C 00989DC0 00989E78 00954960
D3_LIFTED_DECL(00954C18);

namespace {
using namespace d3pawn;
using d3v::fma1;

struct Cylinder { float x, y, z, r, h, half, top, bottom; };

// 00954960
template <class M> bool pushes(ppu_context* ctx, uint32_t p, float* now, bool* have_now)
{
    const uint32_t mesh = M::r32(p + 0x384);
    if (!mesh || !(M::r32(p + 0xB0) & 1)) return false;
    const uint32_t mode = M::r8(p + 0x5E0);
    if (mode == 4 || mode == 10) return false;
    if ((M::r32(p + 0x524) & 0x400) && M::r8(p + 0x2C68) == 3) return false;
    if ((int32_t)M::r32(p + 0x7C4) <= 0) return false;
    if (high_mode(mode)) {
        if (M::r8(p + 0x10DC) != 7) return true;
        const uint32_t cls = M::r32(kInstallationClass);
        if (!cls) {                                         // before the class is made
            ctx->gpr[3] = p;
            D3_CALL(M, ctx, 00954960);
            return (uint32_t)ctx->gpr[3] != 0;
        }
        return !(M::r32((is_a<M>(p, cls) ? p : 0) + 0x2E58) & 0x20000000);
    }
    const float until = fma1(d3_rf<M>(p + 0x51C), d3_rf<M>(0x00954958), d3_rf<M>(mesh + 0x1D0));
    if (!*have_now) {
        *now = d3_rf<M>(world_info<M>() + 0x3C8);
        *have_now = true;
    }
    if (until < *now) return false;
    const uint32_t f = M::r32(p + 0xAC);
    if ((f & 0xC0000000) == 0xC0000000 || (f & 0x01000000)) return false;
    const uint32_t s = M::r8(p + 0x10DC);
    return s == 0 || s == 6;
}

template <class M> uint32_t size_entry(uint32_t p)
{
    return M::r32(M::r32(M::r32(p + 0x460) + 0x378) + 0xA4) + M::r8(p + 0x453) * 100;
}

// 0026D238 for a component with an owner: its transform is to be updated.
template <class M> void update_transform(ppu_context* ctx, uint32_t comp)
{
    const uint32_t owner = M::r32(comp + 0x4C);
    if (!owner) {
        ctx->gpr[3] = comp;
        D3_CALL(M, ctx, 0026D238);
        return;
    }
    M::w32(comp + 0x50, M::r32(comp + 0x50) | 0x20000000);
    const uint32_t f = M::r32(owner + 0xAC);
    if (((f & 0xC0000000) != 0xC0000000) && !(f & 0x01000000)) return;
    if (f & 0x08000000) return;
    const uint64_t o = M::r64(owner + 8);
    if ((o & 0x2000000000000000ull) || (o & 0x600)) return;
    ctx->gpr[3] = owner;
    ctx->gpr[4] = 0;
    vcall<M>(ctx, slot<M>(owner, 0x330));
}

// 009300F8
template <class M> void size_parts(ppu_context* ctx, uint32_t p)
{
    const uint32_t e = size_entry<M>(p);
    if (!e) return;
    uint32_t kind = kind_entry<M>(p);
    if (!kind) return;
    const uint32_t mesh = M::r32(p + 0x384);
    if (!mesh) return;
    const float scale = d3_rf<M>(mesh + 0x1B8);
    const float cr = scale * d3_rf<M>(kind + 0x94), ch = scale * d3_rf<M>(kind + 0x90);
    const float h = d3_rf<M>(e + 8) * cr, r = d3_rf<M>(e + 0xC) * ch;
    const uint32_t cyl = M::r32(p + 0x388);
    if (cyl) {
        d3_wf<M>(cyl + 0x1D8, r);
        d3_wf<M>(cyl + 0x1DC, h);
        ctx->gpr[1] -= 0x100;
        update_transform<M>(ctx, cyl);
        ctx->gpr[1] += 0x100;
        kind = kind_entry<M>(p);
    }
    const float sr = d3_rf<M>(p + 0x70) * scale * d3_rf<M>(kind + 0x9C);
    const float sh = d3_rf<M>(p + 0x78) * scale * d3_rf<M>(kind + 0x98);
    const uint32_t e2 = size_entry<M>(p), parts = M::r32(p + 0x7C0);
    const float v4 = d3_rf<M>(e2 + 0x10) * sr, v0 = d3_rf<M>(e2 + 0x14) * sh;
    d3_wf<M>(parts + 4, v4);
    d3_wf<M>(parts + 0, v0);
    const uint32_t extra = M::r32(p + 0x2CB8);
    const int32_t n = (int32_t)M::r32(extra + 0x54);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t s = M::r32(extra + 0x50) + (uint32_t)i * 28, d = parts + 32 + (uint32_t)i * 32;
        d3_wf<M>(d + 4, d3_rf<M>(s + 8) * sr);
        d3_wf<M>(d + 0, d3_rf<M>(s + 0xC) * sh);
    }
}

// 009547E0: how far b's radius counts at (x, y): all of it inside its height, less towards its rounded ends.
template <class M> float overlap(float x, float y, const Cylinder& a, const Cylinder& b)
{
    const float dy = y - b.y, dx = x - b.x, rr = a.r + b.r;
    const float d2 = fma1(dx, dx, dy * dy);
    if (!(d2 <= rr * rr)) return d3_rf<M>(0x00089B90);
    if (!(a.bottom <= b.top)) return d3_rf<M>(0x00089B90);
    if (!(a.top >= b.bottom)) return d3_rf<M>(0x00089B90);
    const bool top_below = a.top < b.top, bottom_above = b.bottom < a.bottom;
    if (top_below && bottom_above) return b.r;
    if (b.top < a.top && a.bottom < b.bottom) return b.r;
    const float one = d3_rf<M>(0x00089B94), inv = one / b.half;
    float up = b.r, down = b.r;
    if (top_below && !(b.bottom >= a.top)) {
        const double d = (double)d3_rf<M>(0x00089B90) - (double)(a.top - b.z);
        const float low = d >= 0.0 ? a.top : b.z, high = d >= 0.0 ? b.z : a.top, dist = high - low;
        if (!(dist <= b.h)) up = b.r * -fma1(dist - b.h, inv, -one);
    }
    if (!(a.bottom >= b.top) && bottom_above) {
        const double d = (double)d3_rf<M>(0x00089B90) - (double)(a.bottom - b.z);
        const float low = d >= 0.0 ? a.bottom : b.z, high = d >= 0.0 ? b.z : a.bottom, dist = high - low;
        if (!(dist <= b.h)) down = b.r * -fma1(dist - b.h, inv, -one);
    }
    return (up - down) >= 0.0f ? up : down;
}

// the part's cylinder; the place is already there
template <class M> void cylinder(Cylinder& c, uint32_t part, float half)
{
    c.z += d3_rf<M>(part + 8);
    c.r = d3_rf<M>(part + 4);
    c.h = d3_rf<M>(part);
    c.half = c.h * half;
}

// the weight a pawn pushes with: a virtual (0 everywhere so far), its size entry's and its configuration's
template <class M> uint32_t weight(ppu_context* ctx, uint32_t p, uint32_t e)
{
    const uint32_t d = slot<M>(p, 0xDFC);
    uint32_t v = 0;
    if (d != 0x019660F8) {                                  // 000C4800: 0
        ctx->gpr[3] = p;
        vcall<M>(ctx, d);
        v = (uint32_t)ctx->gpr[3];
    }
    v += M::r32(e + 0x28);
    const uint32_t cfg = M::r32(p + 0x5EC);
    return cfg ? v + M::r32(cfg + 0x190) : v;
}

template <class M> bool controller_3E0(ppu_context* ctx, uint32_t p)
{
    const uint32_t c = M::r32(p + 0x460), code = M::r32(slot<M>(c, 0x3E0));
    if (code == 0x0092230C) {
        const uint32_t a = M::r32(c + 0x438);
        return a && M::r8(M::r32(M::r32(a + 0x148) + 0x218) + (M::r32(a + 0x40) << 8) + 3) != 0;
    }
    ctx->gpr[3] = c;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3] != 0;
}

// the virtual at + 0xCB0: is the pawn on the ground?
template <class M> bool grounded(ppu_context* ctx, uint32_t p)
{
    if (slot<M>(p, 0xCB0) == 0x01961118 && slot<M>(p, 0xCAC) == 0x01961110) {
        uint32_t v = M::r8(p + 0x1037);
        if (v == 3) v = M::r8(p + 0x451);
        return v == 0 || v == 2;
    }
    ctx->gpr[3] = p;
    vcall<M>(ctx, slot<M>(p, 0xCB0));
    return (uint32_t)ctx->gpr[3] != 0;
}

template <class M> bool flagged(uint32_t p) { return (M::r32(p + 0x520) & 0x8000) || (M::r32(M::r32(p + 0x5EC) + 0x14C) & 0x40000000); }


// 00954490: a target 1 (or less) away holds the move on a circle around it
template <class M> void hold_target(ppu_context* ctx, uint32_t p, uint32_t out)
{
    if (M::r8(p + 0x840) != 2 || !M::r32(p + 0x13C8)) return;
    const float ez = (d3_rf<M>(p + 0x5C) + d3_rf<M>(out + 8)) - d3_rf<M>(p + 0x904);
    float dx = (d3_rf<M>(p + 0x54) + d3_rf<M>(out)) - d3_rf<M>(p + 0x8FC);
    float dy = (d3_rf<M>(p + 0x58) + d3_rf<M>(out + 4)) - d3_rf<M>(p + 0x900);
    if (fabsf(ez) > d3_rf<M>(0x00954480)) return;
    const float d2 = fma1(dx, dx, dy * dy), d = (float)sqrt((double)d2), reach = d3_rf<M>(0x00954484);
    if (d > reach) return;
    const float far_ = reach - d;
    if (!(d2 <= d3_rf<M>(0x00954488))) {
        ctx->fpr[1] = dy;
        ctx->fpr[2] = dx;
        D3_CALL(M, ctx, 00A8B0E4);
        const double angle = ctx->fpr[1];
        ctx->gpr[4] = 1;
        D3_CALL(M, ctx, 00A8BAF4);
        dx = (float)ctx->fpr[1];
        ctx->fpr[1] = angle;
        ctx->gpr[4] = 0;
        D3_CALL(M, ctx, 00A8BAF4);
        dy = (float)ctx->fpr[1];
    }
    const float px = d3_rf<M>(p + 0x54), py = d3_rf<M>(p + 0x58), oy = d3_rf<M>(out + 4);
    const float nx = fma1(dx, far_, px + d3_rf<M>(out)), ny = fma1(dy, far_, py + oy);
    d3_wf<M>(out, nx - px);
    d3_wf<M>(out + 4, ny - py);
}

// 00954330: inside its own ring around a target the move is bent out of it
template <class M> void bend_out(uint32_t p, uint32_t out)
{
    const uint32_t s = M::r8(p + 0x840);
    if (s > 5 || s == 3 || s == 4) return;
    if (s == 5 && !(M::r32(p + 0xF80) & 0x20000000)) return;
    if (!(M::r32(p + 0x7E0) & 0x80000000)) return;
    const uint32_t cfg = M::r32(p + 0x5EC), mode = M::r8(p + 0x5E0);
    const float px = d3_rf<M>(p + 0x54), py = d3_rf<M>(p + 0x58);
    float r = d3_rf<M>(cfg + 0x188) * d3_rf<M>(mode == 2 || mode == 3 ? 0x00954328 : 0x0095432C);
    const float ty = d3_rf<M>(p + 0x8F4), y = py + d3_rf<M>(out + 4), x = px + d3_rf<M>(out);
    const float scale = d3_rf<M>(M::r32(p + 0x384) + 0x1B8), tx = d3_rf<M>(p + 0x8F0);
    r = r * scale;
    const float dy = y - ty, dx = x - tx, d2 = fma1(dx, dx, dy * dy);
    if (d2 > r * r) return;
    if (!(M::r32(p + 0x844) & 0x10000)) return;
    const float in = r - (float)sqrt((double)d2), w = d3_rf<M>(cfg + 0x18C);
    const uint32_t pitch = M::r32(p + 0x92C), yaw = M::r32(p + 0x930);
    const float cp = d3_rf<M>(kSin + ((pitch + 16384) & 0xFFFC)), cy = d3_rf<M>(kSin + ((yaw + 16384) & 0xFFFC)), sy = d3_rf<M>(kSin + (yaw & 0xFFFC));
    const float ex = fma1(w, in * (cp * cy), x), ey = fma1(w, in * (cp * sy), y);
    d3_wf<M>(out, ex - px);
    d3_wf<M>(out + 4, ey - d3_rf<M>(p + 0x58));
}
}  // namespace

template <class M> void d3_PawnPush(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], out = (uint32_t)ctx->gpr[4];
    const uint64_t r3 = ctx->gpr[3], r4 = ctx->gpr[4], r1 = ctx->gpr[1];
    M::w32(p + 0x7CC, M::r32(p + 0x7CC) & 0x7FFFFFFF);
    if (!M::r32(p + 0x460)) return;
    if (high_mode(M::r8(p + 0x5E0))) return;
    ctx->gpr[1] = r1 - 0x1E0;
    const auto leave = [&] { ctx->gpr[1] = r1; };
    float now = 0;
    bool have_now = false;
    if (!pushes<M>(ctx, p, &now, &have_now)) return leave();
    size_parts<M>(ctx, p);
    const float zero = d3_rf<M>(0x00954BE8);
    uint32_t part = M::r32(p + 0x7C0);
    M::w32(part + 8, 0);
    part = M::r32(p + 0x7C0);
    if (M::r32(part + 0xC) != 0xFFFFFFFFu) {
        uint32_t mesh = M::r32(p + 0x384);
        if (mesh) {
            const uint32_t cls = M::r32(kSkelMeshClass);
            if (!cls) {                                     // before the class is made
                leave();
                ctx->gpr[3] = r3, ctx->gpr[4] = r4;
                D3_LIFTED(M, ctx, 00954C18);
                return;
            }
            if (!is_a<M>(mesh, cls)) mesh = 0;
        }
        const float z = bone_place<M>(mesh, 0)[2];
        d3_wf<M>(part + 8, d3_rf<M>(part) - (d3_rf<M>(p + 0x5C) - z));
    }
    const d3v::V3 at = part_place<M>(p, 0);
    const float half = d3_rf<M>(0x00954BEC);
    Cylinder a = { at.x, at.y, at.z };
    cylinder<M>(a, M::r32(p + 0x7C0), half);
    const float mx = d3_rf<M>(out), my = d3_rf<M>(out + 4);
    float mz = d3_rf<M>(out + 8);
    if (grounded<M>(ctx, p) && !(d3_rf<M>(out + 8) >= zero)) mz = zero;
    const uint32_t entry = size_entry<M>(p);
    float x = a.x + mx, y = a.y + my, z = a.z + mz;
    a.top = z + a.h;
    a.bottom = z - a.h;
    uint32_t mine = 0;
    if (entry) mine = weight<M>(ctx, p, entry);
    if (player_mode(M::r8(p + 0x5E0)) && controller_3E0<M>(ctx, p)) mine = 1;

    uint32_t known = 0;                                     // the last class found to be a game pawn's
    for (uint32_t q = M::r32(world_info<M>() + 0x454); q; q = M::r32(q + 0x1EC)) {
        if (q == p) continue;
        const uint32_t cls = M::r32(kGamePawnClass);
        if (!cls) {
            leave();
            ctx->gpr[3] = r3, ctx->gpr[4] = r4;
            D3_LIFTED(M, ctx, 00954C18);
            return;
        }
        const uint32_t qc = M::r32(q + 0x34);
        if (!qc || (qc != known && !is_a<M>(q, cls))) continue;
        known = qc;
        if (!pushes<M>(ctx, q, &now, &have_now)) continue;
        const uint32_t flags = M::r32(p + 0x520), group = M::r32(p + 0x7B0);
        if (group) {
            const uint32_t other = M::r32(q + 0x7B0);
            if (other && other != group) continue;
        }
        if ((flags & 2) && in_list<M>(p, q)) continue;
        const float least = d3_rf<M>(0x00954BF8);
        for (int32_t k = 0; k < (int32_t)M::r32(q + 0x7C4); k++) {
            const uint32_t qp = M::r32(q + 0x7C0) + (uint32_t)k * 32;
            if (d3_rf<M>(qp + 4) < least || d3_rf<M>(qp) < least) continue;
            const d3v::V3 bp = part_place<M>(q, (uint32_t)k);
            Cylinder b = { bp.x, bp.y, bp.z };
            cylinder<M>(b, qp, half);
            b.top = b.z + b.h;
            b.bottom = b.z - b.h;
            const float deep = overlap<M>(x, y, a, b);
            if (deep < d3_rf<M>(0x00954BFC)) continue;
            if (flagged<M>(p) && flagged<M>(q)) continue;
            const float want = a.r + deep;
            if (q == M::r32(p + 0x13C8)) M::w32(p + 0x12B0, M::r32(p + 0x12B0) | 0x40000);
            if (in_list<M>(p, q)) {
                M::w32(p + 0x12B0, M::r32(p + 0x12B0) | 0x2000);
                M::w32(q + 0x12B0, M::r32(q + 0x12B0) | 0x2000);
            }
            const uint32_t qmode = M::r8(q + 0x5E0);
            if (player_mode(qmode)) M::w32(p + 0x12B0, M::r32(p + 0x12B0) | 0x1000);
            if (player_mode(M::r8(p + 0x5E0))) M::w32(q + 0x12B0, M::r32(q + 0x12B0) | 0x1000);
            uint32_t theirs = 0;
            const uint32_t qe = size_entry<M>(q);
            if (qe) theirs = weight<M>(ctx, q, qe);
            if (player_mode(M::r8(q + 0x5E0)) && controller_3E0<M>(ctx, q)) theirs = 1;
            if ((int32_t)mine > (int32_t)theirs) continue;
            const float cone = d3_rf<M>(M::r32(p + 0x5EC) + 0x1C8);
            float bx, by, bz, ox, oy, oz;
            if (!(cone <= zero)) {                          // only against the part in front of it
                ctx->fpr[1] = y - a.y;
                ctx->fpr[2] = x - a.x;
                D3_CALL(M, ctx, 00A8C07C);
                ctx->gpr[3] = p;
                ctx->fpr[2] = (float)((double)(float)(double)(int32_t)M::r32(p + 0x64) * [] { const uint64_t v = M::r64(0x00954C00); double d; memcpy(&d, &v, 8); return d; }());
                vcall<M>(ctx, slot<M>(p, 0xBC8));
                const uint64_t v = M::r64(0x00954C08);
                double deg;
                memcpy(&deg, &v, 8);
                const float lim = (float)((double)d3_rf<M>(M::r32(p + 0x5EC) + 0x1C8) * deg);
                if (fabs(ctx->fpr[1]) > fabs((double)lim)) continue;
                // 000E1564: the direction of the rotation at + 0x60
                const uint32_t pitch = M::r32(p + 0x60), yaw = M::r32(p + 0x64);
                const float cp = d3_rf<M>(kSin + ((pitch + 16384) & 0xFFFC)), cy = d3_rf<M>(kSin + ((yaw + 16384) & 0xFFFC)), sy = d3_rf<M>(kSin + (yaw & 0xFFFC));
                const float fx = cp * cy, fy = cp * sy;
                const float along = -(fx * (a.x - b.x)) + -(fy * (a.y - b.y));
                if (along < zero || want < along) continue;
                const float s = want - along;
                bx = a.x, by = a.y, bz = a.z;
                ox = -(fx * s), oy = -(fy * s), oz = zero;
            } else {
                const uint32_t kind = M::r32(M::r32(M::r32(q + 0x460) + 0x398) + 0xC8) + M::r8(q + 0x455) * 196;
                float fromx = x, fromy = y;
                if (M::r8(kind + 0x64)) fromx = a.x, fromy = a.y;      // from where it is, not from where it goes
                float dx = fromx - b.x, dy = fromy - b.y;
                const float d2 = fma1(zero, zero, fma1(dx, dx, dy * dy));
                if (!(d2 <= d3_rf<M>(0x00954C10))) {
                    ctx->fpr[1] = dy;
                    ctx->fpr[2] = dx;
                    D3_CALL(M, ctx, 00A8B0E4);
                    const double angle = ctx->fpr[1];
                    ctx->gpr[4] = 1;
                    D3_CALL(M, ctx, 00A8BAF4);
                    dx = (float)ctx->fpr[1];
                    ctx->fpr[1] = angle;
                    ctx->gpr[4] = 0;
                    D3_CALL(M, ctx, 00A8BAF4);
                    dy = (float)ctx->fpr[1];
                }
                bx = b.x, by = b.y, bz = b.z;
                ox = dx * want, oy = dy * want, oz = zero * want;
            }
            M::w32(p + 0x12B0, M::r32(p + 0x12B0) | 0x8000);
            M::w32(p + 0x7CC, M::r32(p + 0x7CC) | 0x80000000);
            x = bx + ox;
            y = by + oy;
            z = bz + oz;
        }
    }
    d3v::V3 e = part_place<M>(p, 0);
    d3_wf<M>(out, x - e.x);
    e = part_place<M>(p, 0);
    d3_wf<M>(out + 4, y - e.y);
    if (player_mode(M::r8(p + 0x5E0))) {
        hold_target<M>(ctx, p, out);
        bend_out<M>(p, out);
    }
    leave();
}
template void d3_PawnPush<MemDirect>(ppu_context*);
template void d3_PawnPush<MemOverlay>(ppu_context*);
