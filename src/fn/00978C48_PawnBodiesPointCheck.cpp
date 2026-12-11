// D3FN 00978C48 PawnBodiesPointCheck ret=r3 unused=f1 depth=3
// unused=f1: f1 is the last body's scratch from 00630CC0/004CAB78; its one caller that hands it on sits at Pawn slot 0x9FC, which no call site loads.
// Does a box that stands still touch the bodies of a pawn's physics asset? Called for each pawn by the clash lines of
// attacks (0097BBE8). Every body: its bone (a name looked up in the mesh), the bone's matrix with directions of length 1,
// and the 15 axes against its box (src/d3/box_check.h). With them 004CB194, 004C32C4, 004CAB78, 00630CC0, 005E7DA0,
// 0120D2E0 and 0093003C inside.
//
// Most bodies are far away: a body whose bone is further from the box than its own box can reach is left out before its
// matrix is made. The bodies are gone through in groups, so that what they read is fetched early.
//
// Pawn: 384 its mesh, 810 parts of the body (36 bytes), 81C/820 states of bodies (number, bits). Component: 4C owner, 90
// its matrix, 1B8 1BC scales, 1E4 mesh, 230 physics asset (3C/40 bodies). Body: 48 its shapes, 84 bone, 8C flags, 90 its
// physical material (9C its property: 49 part, 54 bits, E0 a count).
#include "d3/asset_bodies.h"

D3_LIFTED_DECL(00978C48);

using namespace d3box;

namespace {

template <class M> inline bool is_a(uint32_t object, uint32_t cls)
{
    for (uint32_t k = M::r32(object + 0x34); k; k = M::r32(k + 0x40))
        if (k == cls) return true;
    return false;
}

// 0093003C: the row of the pawn's table in force, or 0.
template <class M> inline uint32_t table_row(uint32_t pawn)
{
    const uint32_t t = M::r32(pawn + 0x5EC);
    if (!t) return 0;
    const uint32_t i = M::r8(pawn + 0x102F);
    if ((int32_t)i >= (int32_t)M::r32(pawn + 0x6EC)) return 0;
    uint32_t o = M::r32(M::r32(pawn + 0x6E8) + i * 4);
    if (!o) return 0;
    if (M::r8(pawn + 0x102D)) {
        const uint32_t p = M::r32(M::r32(pawn + 0x6F4));
        if (p) o = p;
    }
    return M::r32(o + 0x134) + M::r32(t + 0x118) * 168;
}

struct Check {
    uint32_t pawn, comp, loc_ea, ext_ea, frame;
    Place box;                  // the standing box
    bool box_ok, even;          // its numbers are usual; the three scales are the same
    V3 scale, place, normal;    // of the last hit: where, and which way out
    Bones b;
    bool tame, shapes_read = false;
    float f;
    double least;
    Shape sh;

    // Surely no hit, from the bone's place alone: the bone's box lies within `reach` of it along each direction of the
    // world (its matrix has directions no longer than 1). Wants a set with one box and nothing else, and usual numbers
    // (then `tame` is set, and `sh` holds the box).
    template <class M> bool far_away(uint32_t body, uint32_t at)
    {
        tame = false;
        if (!at || !box_ok || !even) return false;
        // `even` is the game's own test (1e-4 apart, absolute); the bone's offset below is measured with one scale for
        // all three, which is only near enough when they agree relatively too -- a skip must never be wrong, so when
        // they do not, the body is looked at in full (and `tame` stays off).
        const float big = __builtin_fmaxf(__builtin_fmaxf(__builtin_fabsf(scale.x), __builtin_fabsf(scale.y)), __builtin_fabsf(scale.z));
        if (!(__builtin_fabsf(scale.x - scale.y) <= 1e-4f * big && __builtin_fabsf(scale.y - scale.z) <= 1e-4f * big)) return false;
        const V4 q = v4_ld<M>(at), t = v4_ld<M>(at + 16), qq = q * q;
        const float len = (qq[0] + qq[1]) + (qq[2] + qq[3]), s = t[3];
        if (!(len > 0.99f && len < 1.01f && s > 0.01f && s < 100.0f && s * s * s * b.det > 4e-4f)) return false;
        V4 at3 = v4_madd(V4_SPLAT(t, 0), b.l[0], b.k.nz);
        at3 = v4_madd(V4_SPLAT(t, 1), b.l[1], at3);
        at3 = v4_madd(V4_SPLAT(t, 2), b.l[2], at3) + b.l[3];
        const V4 d = vabs(at3 - box.at);
        const uint32_t set = body + 0x48;
        if (M::r32(set + 0x10) != 1 || (int32_t)M::r32(set + 0x28) > 0) return false;
        const uint32_t e = M::r32(set + 0xC);
        if (!shapes_read) {
            shapes_read = true;
            f = scale.x * d3_rf<M>(0x0025ACA0);
            least = Numbers::get<M>().least;
        }
        sh = shape<M>(e, f);
        // the sums of each row's sizes, at once
        const V4 a0 = vabs(sh.e[0]), a1 = vabs(sh.e[1]), a2 = vabs(sh.e[2]), a3 = vabs(sh.e[3]);
        const V4 lo0 = V4_SHUF(a0, a1, 0, 1, 4, 5), lo1 = V4_SHUF(a2, a3, 0, 1, 4, 5), hi0 = V4_SHUF(a0, a1, 2, 3, 6, 7), hi1 = V4_SHUF(a2, a3, 2, 3, 6, 7);
        // the matrix's last column, signed: a -1 in the corner is not a plain place (the centre would be the other way)
        const V4 w = (V4){ sh.e[0][3], sh.e[1][3], sh.e[2][3], sh.e[3][3] };
        if (v4_bits((V4u)(w != (V4){ 0.0f, 0.0f, 0.0f, 1.0f })) || least != 0.0001) return false;
        const V4 sum = V4_SHUF(lo0, lo1, 0, 2, 4, 6) + V4_SHUF(lo0, lo1, 1, 3, 5, 7) + V4_SHUF(hi0, hi1, 0, 2, 4, 6);
        V4 size = vabs(sh.half);
        size[3] = big;              // the largest of the three scales, so the reach is never short
        const V4 part = sum * size;
        const float reach = (part[0] + part[1] + part[2] + part[3]) * 1.001f;
        const V4 edge = (v4_splat(reach) + vabs(box.size)) + v4_splat(1e-5f) * (vabs(at3) + vabs(box.at)) + v4_splat(0.01f);
        tame = (bits(gt(v4_splat(1e9f), d)) & 7) == 7 && reach < 1e9f;
        return (bits(gt(d, edge)) & 7) != 0 && tame;
    }

    // Does the box touch the body? `place` and `normal` are set when it does.
    template <class M> bool hit(ppu_context* ctx, uint32_t body, uint32_t at)
    {
        V4 m[4];
        b.matrix<M>(at, m);
        if (tame) {                 // nearly all that do not touch: lengths and directions are only about right here
            V4 x, y, z, g[4], a[3], c;
            turn3(m, x, y, z);
            const V4 len = v4_madd(z, z, v4_madd(y, y, x * x)), by = v4_splat(1.0f) / v4_sqrt(len);
            g[0] = m[0] * V4_SPLAT(by, 0);
            g[1] = m[1] * V4_SPLAT(by, 1);
            g[2] = m[2] * V4_SPLAT(by, 2);
            g[3] = m[3];
            turned(sh, g, scale, b.k.nz, a, c);
            if ((bits(gt(len, v4_splat(1e-6f))) & 7) == 7 && finite3(a[0] + a[1] + a[2] + c) && apart(a, c, sh.half, box, vabs(m[3]))) return false;
        }
        if (!unit_directions<M>(m, 0x00978C20, 0x00978C30, 0x00978C38)) return false;
        const uint32_t set = body + 0x48;
        if (tame) {
            Numbers num;
            num.least = least;
            num.template rest<M>();
            V4 a[3], c;
            turned(sh, m, scale, b.k.nz, a, c);
            if (num.usual() && finite3(a[0] + a[1] + a[2] + c)) {
                Out o;
                if (!overlap(a, c, sh.half, box, o)) return false;
                normal = o.n;
                place = { fma1(o.n.x, o.time, box.at[0]), fma1(o.n.y, o.time, box.at[1]), fma1(o.n.z, o.time, box.at[2]) };
                return true;
            }
        }
        const bool usual = box_ok && finite3(m[0]) && finite3(m[1]) && finite3(m[2]) && finite3(m[3]);
        if (usual) {
            const bool any = even;
            if ((int32_t)M::r32(set + 0x28) <= 0) {
                if (!any) return false;
                const int r = boxes<M>(set, m, scale, box, b.k, place, normal);
                if (r >= 0) return r != 0;
            }
        }
        // convex bodies, or numbers that are not usual: the original
        for (int i = 0; i < 4; i++) v4_st<M>(frame + 0x90 + 16 * i, v4_fix(m[i]));
        d3_wf<M>(frame + 0xD0, scale.x);
        d3_wf<M>(frame + 0xD4, scale.y);
        d3_wf<M>(frame + 0xD8, scale.z);
        for (uint32_t i = 0xE0; i < 0x128; i += 4) M::w32(frame + i, i == 0x100 || i == 0x120 ? 0xFFFFFFFFu : 0u);
        put<M>(frame + 0xE4, place);
        put<M>(frame + 0xF0, normal);
        ctx->gpr[1] = frame;
        ctx->gpr[3] = set;
        ctx->gpr[4] = frame + 0xDC;
        ctx->gpr[5] = frame + 0x90;
        ctx->gpr[6] = frame + 0xD0;
        ctx->gpr[7] = loc_ea;
        ctx->gpr[8] = ext_ea;
        D3_CALL(M, ctx, 00630CC0);
        place = d3v::rd3<M>(frame + 0xE4);
        normal = d3v::rd3<M>(frame + 0xF0);
        return (uint32_t)ctx->gpr[3] == 0;
    }

    template <class M> static void put(uint32_t ea, const V3& v)
    {
        d3_wf<M>(ea, v.x);
        d3_wf<M>(ea + 4, v.y);
        d3_wf<M>(ea + 8, v.z);
    }
};

enum { kNone, kOff, kOn };

// The state the pawn keeps for a body, when the body's property asks for it: none, or its bit off or on.
template <class M> inline int state(uint32_t pawn, uint32_t prop, int32_t body, uint32_t asks, uint32_t bit)
{
    if (!prop || !(M::r32(prop + 0x54) & asks) || body < 0) return kNone;
    const int32_t n = (int32_t)M::r32(pawn + 0x820);
    if (n <= 0) return kNone;
    const uint32_t data = M::r32(pawn + 0x81C);
    for (int32_t i = 0; i < n; i++) {
        const uint32_t e = data + (uint32_t)i * 8;
        if ((int32_t)M::r32(e) != body) continue;
        if (!e) return kNone;
        return M::r32(e + 4) & bit ? kOn : kOff;
    }
    return kNone;
}

}  // namespace

template <class M> void d3_PawnBodiesPointCheck(ppu_context* ctx)
{
    const uint64_t arg[7] = { ctx->gpr[3], ctx->gpr[4], ctx->gpr[5], ctx->gpr[6], ctx->gpr[7], ctx->gpr[8], ctx->gpr[9] };
    const uint32_t pawn = (uint32_t)arg[0], res = (uint32_t)arg[1], from_ea = (uint32_t)arg[5];
    const bool stop = (uint32_t)arg[6] != 0;
    const uint64_t sp = ctx->gpr[1];
    const auto original = [&] {                 // a class not registered yet: nothing that counts was done so far
        for (int i = 0; i < 7; i++) ctx->gpr[3 + i] = arg[i];
        ctx->gpr[1] = sp;
        D3_LIFTED(M, ctx, 00978C48);
    };
    Check c;
    c.pawn = pawn;
    c.comp = M::r32(pawn + 0x384);
    uint32_t asset = 0;
    if (c.comp) {
        const uint32_t cls = M::r32(0x0199B05C);
        if (!cls) return original();
        if (is_a<M>(c.comp, cls)) asset = M::r32(c.comp + 0x230);
    }
    if (!asset) {
        ctx->gpr[3] = 1;
        return;
    }
    c.loc_ea = (uint32_t)arg[2];
    c.ext_ea = (uint32_t)arg[3];
    c.frame = (uint32_t)sp - 0x240;
    const float sc = d3_rf<M>(c.comp + 0x1B8);
    V3 s = { d3_rf<M>(c.comp + 0x1BC) * sc, d3_rf<M>(c.comp + 0x1C0) * sc, d3_rf<M>(c.comp + 0x1C4) * sc };
    const uint32_t owner = M::r32(c.comp + 0x4C);
    if (owner) {
        const float f = d3_rf<M>(owner + 0x6C);
        s.x *= d3_rf<M>(owner + 0x70) * f;
        s.y *= d3_rf<M>(owner + 0x74) * f;
        s.z *= d3_rf<M>(owner + 0x78) * f;
    }
    if (const uint32_t row = table_row<M>(pawn)) {
        const float f = d3_rf<M>(row + 0xA0);
        s.x *= f;
        s.y *= f;
        s.z *= f;
    }
    c.scale = s;
    const float zero = d3_rf<M>(0x00978C24);
    float best = d3_rf<M>(0x00978C28);
    M::w32(res + 0x20, 0x3F800000u);
    c.place = c.normal = { 0.0f, 0.0f, 0.0f };
    bool found = false, ready = false;
    int32_t count = (int32_t)M::r32(asset + 0x40);
    uint32_t data = count > 0 ? M::r32(asset + 0x3C) : 0;
    enum { kGroup = 16 };
    uint32_t bodies[kGroup], at[kGroup], name[kGroup][2], near_[kGroup];
    for (int32_t first = 0; first < count; first += kGroup) {
        const int n = count - first < kGroup ? count - first : kGroup;
        for (int i = 0; i < n; i++) {
            bodies[i] = M::r32(data + (uint32_t)(first + i) * 4);
            fetch<M>(bodies[i] + 0x54);
            fetch<M>(bodies[i] + 0x84);
        }
        int live = 0;
        for (int i = 0; i < n; i++) {
            const uint32_t body = bodies[i], flags = M::r32(body + 0x8C);
            name[i][0] = M::r32(body + 0x84);
            name[i][1] = M::r32(body + 0x88);
            if ((flags & 0x50000000u) != 0x10000000u) continue;
            near_[live++] = (uint32_t)i;
            fetch<M>(M::overlay ? 0 : M::r32(body + 0x54));
            fetch<M>(M::overlay ? 0 : M::r32(body + 0x54) + 64);
            if (!M::overlay && c.b.mesh_read && c.b.size) fetch<M>(c.b.elems + M::r32(c.b.heads + ((name[i][0] & c.b.mask) << 2)) * 20);
        }
        int kept = 0;
        for (int j = 0; j < live; j++) {
            const uint32_t i = near_[j];
            const int32_t bone = c.b.template find<M>(c.comp, name[i][0], name[i][1]);
            if (bone == -1) continue;
            at[i] = c.b.template atom<M>(c.comp, (uint32_t)bone);
            fetch<M>(at[i]);
            near_[kept++] = i;
        }
        if (kept && !ready) {
            ready = true;
            const V3 p = d3v::rd3<M>(c.loc_ea), e = d3v::rd3<M>(c.ext_ea);
            c.box.at = (V4){ p.x, p.y, p.z, 0.0f };
            c.box.size = (V4){ e.x, e.y, e.z, 0.0f };
            const float near1 = d3_rf<M>(0x00630C40);
            c.box_ok = finite3(c.box.at) && finite3(c.box.size) && finite3((V4){ s.x, s.y, s.z, 0.0f }) && near1 == 1e-4f;
            c.even = !(__builtin_fabsf(s.x - s.y) >= near1) && !(__builtin_fabsf(s.y - s.z) >= near1);
        }
        for (int j = 0; j < kept; j++) {
            const uint32_t i = near_[j], body = bodies[i];
            const int32_t index = first + (int32_t)i;
            if (c.template far_away<M>(body, at[i])) continue;
            if (!c.template hit<M>(ctx, body, at[i])) continue;
            const V3 from = d3v::rd3<M>(from_ea), d = { c.place.x - from.x, c.place.y - from.y, c.place.z - from.z };
            const float dist = fma1(d.z, d.z, fma1(d.x, d.x, d.y * d.y));
            const bool nearer = best < zero || !(best <= dist);
            // the property of a body's material
            uint32_t cls = 0;
            const auto property = [&](uint32_t b, bool& ok) -> uint32_t {
                const uint32_t material = M::r32(b + 0x90);
                if (!material) return 0;
                const uint32_t prop = M::r32(material + 0x9C);
                if (!prop) return 0;
                cls = M::r32(0x019A71E4);
                if (!cls) {
                    ok = false;
                    return 0;
                }
                return is_a<M>(prop, cls) ? prop : 0;
            };
            bool ok = true;
            const uint32_t mine = property(body, ok);
            if (!ok) return original();
            if (mine && M::r32(mine + 0x54) & 0x00100000u && (int32_t)M::r32(mine + 0xE0) > 0) {
                ctx->gpr[1] = c.frame;
                ctx->gpr[3] = pawn;
                ctx->gpr[4] = M::r8(mine + 0x49);
                d3_icall<M>(ctx, M::r32(M::r32(M::r32(pawn) + 0xA40)));
                ctx->gpr[1] = sp;
                const int32_t part = (int32_t)ctx->gpr[3];
                count = (int32_t)M::r32(asset + 0x40);
                data = M::r32(asset + 0x3C);
                if (part >= 0 && M::r32(M::r32(pawn + 0x810) + (uint32_t)part * 36) & 0x20000000u) continue;
            }
            if (found) {
                const int32_t other = (int32_t)M::r32(res + 0x24);
                const uint32_t theirs = property(M::r32(data + (uint32_t)other * 4), ok);
                if (!ok) return original();
                const uint32_t asks = stop ? 0x00200000u : 0x02000000u, bit = stop ? 0x40000000u : 0x80000000u;
                if (state<M>(pawn, theirs, other, asks, bit) == kOff) {
                    const int now = state<M>(pawn, mine, index, asks, bit);
                    if (now != kOff || !nearer) continue;
                } else if (state<M>(pawn, mine, index, asks, bit) != kOff && !nearer) continue;
            }
            found = true;
            best = dist;
            M::w32(res, M::r32(c.frame + 0xDC));
            M::w32(res + 0x04, owner);
            Check::put<M>(res + 0x08, c.place);
            Check::put<M>(res + 0x14, c.normal);
            M::w32(res + 0x20, 0);
            M::w32(res + 0x24, (uint32_t)index);
            M::w32(res + 0x28, 0);
            M::w32(res + 0x2C, M::r32(body + 0x90));
            M::w32(res + 0x30, c.comp);
            M::w32(res + 0x34, 0);
            M::w32(res + 0x38, name[i][0]);
            M::w32(res + 0x3C, name[i][1]);
            M::w32(res + 0x40, 0);
            M::w32(res + 0x44, 0xFFFFFFFFu);
            M::w32(res + 0x48, 0);
        }
    }
    ctx->gpr[1] = sp;
    ctx->gpr[3] = !found;
}
template void d3_PawnBodiesPointCheck<MemDirect>(ppu_context*);
template void d3_PawnBodiesPointCheck<MemOverlay>(ppu_context*);
