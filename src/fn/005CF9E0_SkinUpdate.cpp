// D3FN 005CF9E0 SkinUpdate ret=r3,v2 depth=3
// FSkeletalMeshObjectGPUSkin::UpdateDynamicData_RenderThread: the new dynamic data taken over, and the bones of each
// chunk written as the 3x4 matrices the vertex shader reads.
#include "d3/v4.h"

namespace {
enum : uint32_t {
    kLODInfo = 0x04,        // FSkeletalMeshObjectGPUSkin: 24 bytes each
    kExtraFactories = 0x3C,
    kLODs = 0x50,           // 232 bytes each
    kDynamic = 0x5C,
    kDynAtoms = 0x04,       // its data: TArray<FBoneAtom>
    kDynLOD = 0x1C,
    kDynMorphs = 0x20,      // TArray, 8 bytes each: target, weight; count at 0x24
    kDynMorphCount = 0x2C,
    kBoneMatrices = 0x240,  // the vertex factory's: TArray of 48 bytes each
    kBoneMap = 0x1C,        // a chunk, 52 bytes: TArray<WORD>, count at 0x20
};

// TArray::Reset(0) and Add(n), elements of 48 bytes
template <class M> inline void set_count(ppu_context* ctx, uint32_t a, uint32_t n)
{
    uint32_t max = M::r32(a + 8);
    M::w32(a + 4, 0);
    if ((int32_t)max < 0) {
        const uint32_t data = M::r32(a);
        M::w32(a + 8, 0);
        if (data) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = 0;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(a, (uint32_t)ctx->gpr[3]);
        }
        max = M::r32(a + 8);
    }
    if ((int32_t)n > (int32_t)max) {
        const uint32_t data = M::r32(a);
        M::w32(a + 8, n);
        if (data | n) {
            ctx->gpr[3] = data;
            ctx->gpr[4] = (uint32_t)(n * 48);
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(a, (uint32_t)ctx->gpr[3]);
        }
    }
    M::w32(a + 4, n);
}

// An atom as a matrix, its rows across: rotation and scale by columns, then the place.
template <class M> inline void bone(uint32_t from, uint32_t to)
{
    const V4 q = v4_ld<M>(from), t = v4_ld<M>(from + 16);
    const V4 s = V4_SPLAT(t, 3);
    const V4 q2 = s * (q + q);
    const V4 sq = q * q2;
    const V4 a = V4_SHUF(q, q, 0, 1, 0, 0) * V4_SHUF(q2, q2, 1, 2, 2, 0);
    const V4 b = V4_SHUF(q2, q2, 2, 0, 1, 0) * V4_SPLAT(q, 3);
    const V4 d = s - (V4_SHUF(sq, sq, 1, 0, 0, 0) + V4_SHUF(sq, sq, 2, 2, 1, 0));
    const V4 p = a + b, m = a - b;
    const V4 dt = V4_SHUF(d, t, 0, 1, 4, 5), pm = V4_SHUF(p, m, 0, 2, 4, 5);
    const V4 dt2 = V4_SHUF(d, t, 2, 2, 6, 6), pm2 = V4_SHUF(p, m, 1, 1, 6, 6);
    v4_st<M>(to, V4_SHUF(dt, pm, 0, 6, 5, 2));          // dx mx pz tx
    v4_st<M>(to + 16, V4_SHUF(dt, pm, 4, 1, 7, 3));     // px dy my ty
    v4_st<M>(to + 32, V4_SHUF(dt2, pm2, 6, 4, 0, 2));   // mz py dz tz
}

// The matrices of every chunk. which: where the group holds its vertex factories with morphs, and without.
template <class M> inline void matrices(ppu_context* ctx, uint32_t self, uint32_t chunks, uint32_t group, uint32_t with_morphs, uint32_t without)
{
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(chunks + 4); i++) {
        const uint32_t chunk = M::r32(chunks) + i * 52;
        const uint32_t dyn = M::r32(self + kDynamic);
        const uint32_t list = M::r32(group + ((int32_t)M::r32(dyn + kDynMorphCount) > 0 ? with_morphs : without));
        const uint32_t array = M::r32(M::r32(list + i * 4) + kBoneMatrices);
        const uint32_t n = M::r32(chunk + kBoneMap + 4);
        set_count<M>(ctx, array, n);
        if ((int32_t)n <= 0) continue;
        const uint32_t atoms = M::r32(M::r32(self + kDynamic) + kDynAtoms), map = M::r32(chunk + kBoneMap), to = M::r32(array);
        for (uint32_t j = 0; j < n; j++) bone<M>(atoms + ((uint32_t)M::r16(map + j * 2) << 5), to + j * 48);
        M::rd((to + (n - 1) * 48 + 32) & ~15u, &ctx->vr[2], 16);     // v2 as the original leaves it: the last row it stored
    }
}
}  // namespace

template <class M> void d3_SkinUpdate(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], dyn = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x1A0;
    uint32_t morphs_changed = 1;
    if (const uint32_t old = M::r32(self + kDynamic)) {
        if (M::r32(old + kDynLOD) == M::r32(dyn + kDynLOD)) {
            const uint32_t n = M::r32(old + kDynMorphs + 4);
            if (M::r32(dyn + kDynMorphs + 4) == n) {
                const uint32_t a = M::r32(old + kDynMorphs), b = M::r32(dyn + kDynMorphs);
                const float near = d3_rf<M>(0x004864E0);
                uint32_t i = 0;
                for (; (int32_t)i < (int32_t)n; i++) {
                    if (M::r32(a + i * 8) != M::r32(b + i * 8)) break;
                    if (__builtin_fabsf(d3_rf<M>(a + i * 8 + 4) - d3_rf<M>(b + i * 8 + 4)) >= near) break;
                }
                if ((int32_t)i >= (int32_t)n) morphs_changed = 0;
            }
        }
        ctx->gpr[3] = old;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(old) + 4)));
    }
    M::w32(self + kDynamic, dyn);
    const uint32_t lod_index = M::r32(dyn + kDynLOD);
    const uint32_t lod = M::r32(self + kLODs) + lod_index * 232, info = M::r32(self + kLODInfo) + lod_index * 24;
    const uint32_t update_morphs = M::r32(lod + 0x24) ? morphs_changed : 1;
    ctx->gpr[3] = self;
    ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)lod_index;
    D3_CALL(M, ctx, 005CDFE0);
    const uint32_t chunks = (uint32_t)ctx->gpr[3];
    const uint32_t group = M::r32(info + 0x14) && (int32_t)M::r32(lod + 0x9C) > 0 ? lod + 152 : lod + 80;
    if ((int32_t)M::r32(dyn + kDynMorphCount) > 0 || (int32_t)M::r32(group + 4) > 0) matrices<M>(ctx, self, chunks, group, 0x18, 0);
    if (M::r32(self + kExtraFactories)) {
        const uint32_t now = M::r32(self + kDynamic);
        if ((int32_t)M::r32(now + kDynMorphCount) > 0 || (int32_t)M::r32(group + 16) > 0) matrices<M>(ctx, self, chunks, group, 0x24, 0xC);
    }
    ctx->gpr[3] = update_morphs;            // r3 as the original leaves it when it does not call 005CF4E0: what it tested
    if (update_morphs) {
        const uint32_t now = M::r32(self + kDynamic);
        ctx->gpr[3] = M::r32(now + kDynMorphCount);
        if ((int32_t)M::r32(now + kDynMorphCount) > 0) {
            ctx->gpr[3] = lod;
            ctx->gpr[4] = (uint64_t)now + 32;
            D3_CALL(M, ctx, 005CF4E0);
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_SkinUpdate<MemDirect>(ppu_context*);
template void d3_SkinUpdate<MemOverlay>(ppu_context*);
