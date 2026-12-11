// D3FN 00726DE8 UpdateOrbitData ret=r3 unused=f1 depth=3
// FParticleEmitterInstance::UpdateOrbitData(DeltaTime): for every active particle, the orbit modules' offsets chained
// (added, multiplied, or linked through rotations) into the last orbit payload's Offset.
// 00726948 (CalculateOrbitOffset), called only from here, is written into it. The two scratch arrays are still
// allocated, filled and freed as the game does; what they hold in between is kept in registers.
// r3 is appFree's, as in the original (or the instance, with no orbit modules).
// f1 stays unused=: the original's is the last z its sum loop reads back from the scratch offsets, kept here in registers.
#include "d3/particle.h"

void func_00726DE8_lifted(ppu_context*);

namespace {
enum : uint32_t {
    kTrig = 0x019AD65C,         // GMath.TrigFLOAT, 16384 of them
    kMinusZero = 0x01A57100,    // a vector of -0
    kOrigin = 0x01A0C494,       // FVector(0, 0, 0)
    kSmall = 0x00726910,        // 0.0001
    kTo360 = 0x00726914,        // 360: turns to degrees
    kToAngle = 0x001041F4,      // 65536 / 360: degrees to a 16-bit angle
    kMaxModules = 16,
};

struct Matrix {
    d3p_v4 r[4];
};
struct Mod {
    uint32_t off;
    uint32_t mode;
};

template <class M> inline float trig(int32_t angle) { return d3_rf<M>(kTrig + ((uint32_t)angle & 0xFFFCu)); }

struct Orbit {
    d3p_v4 offset, rotation, rate;
    Matrix m;
    bool identity;
};

inline void start(Orbit& o)
{
    o.offset = o.rotation = o.rate = d3p_zero();
    o.identity = true;
}
inline void set_identity(Orbit& o)
{
    o.m.r[0] = d3p_set(1, 0, 0, 0);
    o.m.r[1] = d3p_set(0, 1, 0, 0);
    o.m.r[2] = d3p_set(0, 0, 1, 0);
    o.m.r[3] = d3p_set(0, 0, 0, 1);
}

// 00726948: the offset turned by the rotation, the matrix carried on; the three accumulators start again
template <class M> inline d3p_v4 calculate(Orbit& o, uint32_t payload, d3p_v4 dt, bool plain)
{
    const d3p_v4 rot = d3p_fixnan(d3p_madds(o.rate, dt, o.rotation));
    d3p_st3<M>(payload + kORotation, rot);
    const d3p_v4 off = o.offset;
    const d3p_v4 a = d3p_abs(rot);
    o.offset = o.rotation = o.rate = d3p_zero();
    if (!d3p_any3_ge(a, d3_rf<M>(kSmall))) return off;

    // with the matrix still the identity, the products with it are left out: they change no finite number
    const bool first = o.identity && plain && d3p_all3_lt(a, 3.4028234663852886e+38f);
    if (o.identity && !first) set_identity(o);
    o.identity = false;

    d3p_v4 t = rot;
    if (!first) {
        t = d3p_mul(d3p_splat<1>(rot), o.m.r[1]);
        t = d3p_madds(d3p_splat<0>(rot), o.m.r[0], t);
        t = d3p_madds(d3p_splat<2>(rot), o.m.r[2], t);
    }
    t = d3p_mul(d3p_mul(t, d3p_set1(d3_rf<M>(kTo360))), d3p_set1(d3_rf<M>(kToAngle)));
    const int32_t roll = d3p_fctiwz(d3p_x(t)), pitch = d3p_fctiwz(d3p_y(t)), yaw = d3p_fctiwz(d3p_z(t));
    const float sr = trig<M>(roll), sp = trig<M>(pitch), sy = trig<M>(yaw);
    const float cr = trig<M>((int32_t)((uint32_t)roll + 16384u)), cp = trig<M>((int32_t)((uint32_t)pitch + 16384u)),
                cy = trig<M>((int32_t)((uint32_t)yaw + 16384u));

    const float spsr = sp * sr, crsp = cr * sp;
    const d3p_v4 r0 = d3p_set(cp * cy, cp * sy, sp, 0.0f);
    const d3p_v4 r1 = d3p_set(d3p_maddf(spsr, cy, -(cr * sy)), d3p_maddf(spsr, sy, cr * cy), -(cp * sr), 0.0f);
    const d3p_v4 r2 = d3p_set(-d3p_maddf(crsp, cy, sr * sy), d3p_maddf(cy, sr, -(crsp * sy)), cp * cr, 0.0f);
    const d3p_v4 r3 = d3p_set(d3_rf<M>(kOrigin), d3_rf<M>(kOrigin + 4), d3_rf<M>(kOrigin + 8), 1.0f);
    if (first) {
        o.m.r[0] = r0;
        o.m.r[1] = r1;
        o.m.r[2] = r2;
        o.m.r[3] = r3;
    } else {
        const d3p_v4 base = d3p_ld4<M>(kMinusZero);
        for (int k = 0; k < 4; k++) {
            const d3p_v4 q = o.m.r[k];
            d3p_v4 n = d3p_madd(d3p_splat<0>(q), r0, base);
            n = d3p_madd(d3p_splat<1>(q), r1, n);
            n = d3p_madd(d3p_splat<2>(q), r2, n);
            o.m.r[k] = d3p_madd(d3p_splat<3>(q), r3, n);
        }
    }
    d3p_v4 p = d3p_mul(d3p_splat<1>(off), o.m.r[1]);
    p = d3p_madd(d3p_splat<0>(off), o.m.r[0], p);
    p = d3p_madd(d3p_splat<2>(off), o.m.r[2], p);
    return d3p_fixnan(d3p_add(p, o.m.r[3]));
}
}  // namespace

template <class M> void d3_UpdateOrbitData(ppu_context* ctx)
{
    const uint32_t inst = (uint32_t)ctx->gpr[3];
    const float dt1 = (float)ctx->fpr[1];
    const uint32_t lod = M::r32(inst + kInstLod);
    const int32_t n = (int32_t)M::r32(lod + kLodOrbitModules + 4);
    if (n <= 0) return;
    if (n > (int32_t)kMaxModules) {
        if constexpr (M::overlay) dod3_ovl_call(ctx, 0x00726DE8u);
        else {
            func_00726DE8_lifted(ctx);
            dod3_drain(ctx);
        }
        return;
    }
    const uint32_t lod0 = M::r32(M::r32(M::r32(inst + kInstTemplate) + 0x4C));
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x190;
    const uint32_t slack = (uint32_t)d3p_first_slack(n + 1);
    auto alloc = [&](uint32_t bytes) {
        ctx->gpr[3] = 0;
        ctx->gpr[4] = bytes;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        return (uint32_t)ctx->gpr[3];
    };
    const uint32_t offsets = alloc(slack * 12);
    M::fill(offsets, 0, (uint32_t)(n + 1) * 12);
    const uint32_t places = alloc(slack * 4);
    M::w32(places + (uint32_t)n * 4, 0);

    // each module's payload
    uint32_t off[kMaxModules];
    for (int32_t i = 0; i < n; i++) {
        const uint32_t at = d3p_map_find<M>(inst, M::r32(M::r32(lod0 + kLodOrbitModules) + (uint32_t)i * 4));
        off[i] = at ? M::r32(at) : 0;
        M::w32(places + (uint32_t)i * 4, off[i]);
    }

    const int32_t count = (int32_t)M::r32(inst + kInstCount);
    if (count > 0) {
        const uint32_t indices = M::r32(inst + kInstIndices), stride = M::r32(inst + kInstStride), data = M::r32(inst + kInstData);
        const d3p_v4 dt = d3p_set1(dt1);
        Mod mods[kMaxModules];          // the ones that are on and have a payload
        int valid = -1;
        bool plain = false;
        for (int32_t i = count - 1; i >= 0; i--) {
            const uint32_t p = data + stride * M::r16(indices + (uint32_t)i * 2);
            if (M::r32(p + kPFlags) & 1) continue;
            if (valid < 0) {
                valid = 0;
                const uint32_t list = M::r32(lod + kLodOrbitModules);
                for (int32_t k = 0; k < n; k++) {
                    const uint32_t mod = M::r32(list + (uint32_t)k * 4);
                    if (!(M::r32(mod + kModFlags) >> 25 & 1) || !off[k]) continue;
                    mods[valid].off = off[k];
                    mods[valid++].mode = M::r8(mod + 0x48);
                }
                if (valid) {
                    uint32_t z = M::r32(kOrigin) | M::r32(kOrigin + 4) | M::r32(kOrigin + 8);
                    for (uint32_t w = 0; w < 16; w += 4) z |= M::r32(kMinusZero + w) & 0x7FFFFFFFu;
                    plain = !z;
                }
            }
            Orbit o;
            start(o);
            d3p_v4 sum = d3p_zero();
            uint32_t payload = 0;
            for (int k = 0; k < valid; k++) {
                const uint32_t before = payload;
                payload = p + mods[k].off;
                const uint32_t mode = mods[k].mode;
                if (mode > 2) continue;
                if (mode == 2 && k > 0) sum = d3p_add(sum, calculate<M>(o, before, dt, plain));
                const d3p_v4 a = d3p_ld3<M>(payload + kOOffset), b = d3p_ld3<M>(payload + kORotation),
                             c = d3p_ld3<M>(payload + kORotationRate);
                if (mode == 2) {
                    o.offset = a;
                    o.rotation = b;
                    o.rate = c;
                } else if (mode == 0) {
                    o.offset = d3p_add(o.offset, a);
                    o.rotation = d3p_add(o.rotation, b);
                    o.rate = d3p_add(o.rate, c);
                } else {
                    o.offset = d3p_mul(o.offset, a);
                    o.rotation = d3p_mul(o.rotation, b);
                    o.rate = d3p_mul(o.rate, c);
                }
            }
            if (payload) sum = d3p_add(sum, calculate<M>(o, payload, dt, plain));
            if (const uint32_t last = p + off[n - 1]) d3p_st3<M>(last + kOOffset, sum);
        }
    }
    if (places) {
        ctx->gpr[3] = places;
        D3_CALL(M, ctx, 00010230);
    }
    if (offsets) {
        ctx->gpr[3] = offsets;
        D3_CALL(M, ctx, 00010230);
    }
    ctx->gpr[1] = sp;
}
template void d3_UpdateOrbitData<MemDirect>(ppu_context*);
template void d3_UpdateOrbitData<MemOverlay>(ppu_context*);
