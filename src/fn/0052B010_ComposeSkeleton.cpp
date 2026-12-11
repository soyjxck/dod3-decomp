// D3FN 0052B010 ComposeSkeleton ret=v2 unused=r3 depth=4
// USkeletalMeshComponent::ComposeSkeleton: space bases = parent's space base * local atom, over the required bones; the
// skeletal controls of a bone are applied after it (00529308, asked only for a bone that has one that is on). The bones
// a second list does not mark visible get a zero scale.
#include "d3/bone_atom.h"
// D3ALSO 00529308

namespace {
enum : uint32_t {
    kMesh = 0x1E4,          // USkeletalMeshComponent
    kAnimTree = 0x1F0,
    kPhysicsInstance = 0x234,
    kSpaceBases = 0x250,    // TArray<FBoneAtom>
    kLocalAtoms = 0x25C,    // TArray<FBoneAtom>; count at 0x260
    kRequiredBones = 0x290, // TArray<BYTE>; count at 0x294
    kControlIndex = 0x330,  // TArray<BYTE>: by bone, into the tree's lists of controls
    kPredictedLOD = 0x350,
    kIgnoreControls = 0x384,
    kBoneVisibility = 0x5A8, // TArray<BYTE>; count at 0x5AC
    kRefSkeleton = 0xAC,    // USkeletalMesh: 80-byte bones, the parent's index at 0x40
    kControlLists = 0x10C,  // UAnimTree: 12-byte elements, the first control at 8
    kNextControl = 0x90,    // USkelControlBase
};

// Is there a control of this bone that 00529308 would apply? Its own tests, up to the first call it makes.
template <class M> inline bool any_control(uint32_t self, uint32_t bone, uint32_t no_physics, uint32_t tree, uint32_t all)
{
    if ((int32_t)M::r32(self + kControlIndex + 4) <= 0) return false;
    const uint32_t at = M::r8(M::r32(self + kControlIndex) + bone);
    if (at == 255) return false;
    for (uint32_t c = M::r32(M::r32(tree + kControlLists) + at * 12 + 8); c; c = M::r32(c + kNextControl)) {
        const uint32_t f = M::r32(c + 0x58);
        float strength = d3_rf<M>(c + 0x48);
        if (f >> 28 & 1) {
            float b = d3_rf<M>(c + 0x7C);
            if (f >> 27 & 1) b = d3_rf<M>(0x005292C8) - b;
            strength = strength * b;
        }
        const uint32_t with_physics = f >> 31;
        const bool fits = with_physics == no_physics || with_physics == 0;
        if (!all && (f >> 25 & 1)) continue;
        if ((int32_t)M::r32(self + kPredictedLOD) >= (int32_t)M::r32(c + 0x8C)) continue;
        if (!fits || !(strength > d3_rf<M>(0x005292CC))) continue;
        return true;
    }
    return false;
}
}  // namespace

template <class M> void d3_ComposeSkeleton(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!M::r32(self + kMesh)) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x1D0;
    if (M::r32(self + 0x3BC) >> 17 & 1) {
        D3_CALL(M, ctx, 0052A534);
        M::w32(self + 0x3BC, M::r32(self + 0x3BC) & ~0x20000u);
    }
    uint32_t tree = 0;
    if (const uint32_t anim = M::r32(self + kAnimTree)) {
        uint32_t cls = M::r32(0x0199958C);
        if (!cls) {
            ctx->gpr[3] = 0x01634960;
            D3_CALL(M, ctx, 0026E1A8);
            M::w32(0x0199958C, (uint32_t)ctx->gpr[3]);
            D3_CALL(M, ctx, 0026E068);
            cls = M::r32(0x0199958C);
        }
        if (!cls) tree = anim;
        else
            for (uint32_t c = M::r32(anim + 0x34); c; c = M::r32(c + 0x40))
                if (c == cls) {
                    tree = anim;
                    break;
                }
    }
    const uint32_t done = (uint32_t)ctx->gpr[1] + 0x70;      // a byte for each bone, for the controls
    M::fill(done, 0, M::r32(self + 0x260));
    const uint32_t no_physics = M::r32(self + kPhysicsInstance) == 0;
    const uint32_t locals = M::r32(self + kLocalAtoms), bases = M::r32(self + kSpaceBases);
    uint32_t all = 0, off = 0;
    if (M::r32(0x019BD6DC)) {
        all = M::r32(self + 0x3BC) >> 19 & 1;
        off = (M::r32(self + 0x3A8) >> 25 & 1) && !all;
    }
    const bool controls = tree && M::r32(self + kIgnoreControls) == 0 && !off;

    const D3QuatK k = D3QuatK::get<M>();
    uint32_t count = M::r32(self + kRequiredBones + 4), required = M::r32(self + kRequiredBones);
    uint32_t visible = M::r32(self + kBoneVisibility), locals2 = M::r32(self + kLocalAtoms);
    uint32_t ref = 0;
    for (uint32_t i = 0; (int32_t)i < (int32_t)count; i++) {
        const uint32_t b = M::r8(required + i);
        M::w8(done + b, 1);
        const uint32_t at = b << 5;
        if (M::r8(visible + b) != 1) {
            const uint32_t t = locals2 + at + 16;
            v4_st<M>(t, v4_andc(v4_ld<M>(t), k.w));
        }
        if (b) {
            if (!ref) ref = M::r32(M::r32(self + kMesh) + kRefSkeleton);
            const uint32_t p = bases + (M::r32(ref + b * 80 + 0x40) << 5);
            V4 r, t;
            d3_atom_mul(k, v4_ld<M>(p), v4_ld<M>(p + 16), v4_ld<M>(locals + at), v4_ld<M>(locals + at + 16), &r, &t);
            v4_st<M>(bases + at, r);
            v4_st<M>(bases + at + 16, t);
            M::rd((bases + at + 16) & ~15u, &ctx->vr[2], 16);   // v2 as the original leaves it: the quadword last stored
        } else {
            const uint32_t to = M::r32(self + kSpaceBases);
            uint8_t a[16];
            M::rd(locals2 & ~15u, a, 16);
            M::wr(to & ~15u, a, 16);
            M::rd((locals2 + 16) & ~15u, a, 16);
            M::wr((to + 16) & ~15u, a, 16);
            memcpy(&ctx->vr[2], a, 16);                           // v2 as the original leaves it: the quadword last copied
        }
        if (controls && any_control<M>(self, b, no_physics, tree, all)) {
            ctx->gpr[3] = self;
            ctx->gpr[4] = b;
            ctx->gpr[5] = 1;
            ctx->gpr[6] = no_physics;
            ctx->gpr[7] = tree;
            ctx->gpr[8] = all;
            ctx->gpr[9] = done;
            D3_CALL(M, ctx, 00529308);
            count = M::r32(self + kRequiredBones + 4), required = M::r32(self + kRequiredBones);
            visible = M::r32(self + kBoneVisibility), locals2 = M::r32(self + kLocalAtoms);
            ref = 0;
        }
    }

    const uint32_t n = M::r32(self + kBoneVisibility + 4);
    for (uint32_t b = 0; (int32_t)b < (int32_t)n; b++) {
        if (M::r8(visible + b) == 1) continue;
        const uint32_t at = b << 5;
        const uint32_t l = M::r32(self + kLocalAtoms), s = M::r32(self + kSpaceBases);
        if (b) {
            const uint32_t p = M::r32(M::r32(M::r32(self + kMesh) + kRefSkeleton) + b * 80 + 0x40) << 5;
            const V4 lr = v4_ld<M>(l + p), lt = v4_ld<M>(l + p + 16);
            v4_st<M>(l + at, lr);
            v4_st<M>(l + at + 16, v4_andc(lt, k.w));
            const V4 sr = v4_ld<M>(s + p), st = v4_ld<M>(s + p + 16);
            v4_st<M>(s + at, sr);
            v4_st<M>(s + at + 16, v4_andc(st, k.w));
            M::rd((s + at + 16) & ~15u, &ctx->vr[2], 16);         // v2 as the original leaves it: the quadword last stored
        } else {
            v4_st<M>(l + 16, v4_andc(v4_ld<M>(l + 16), k.w));
            v4_st<M>(s + 16, v4_andc(v4_ld<M>(s + 16), k.w));
            M::rd((s + 16) & ~15u, &ctx->vr[2], 16);              // v2 as the original leaves it: the quadword last stored
        }
    }
    ctx->gpr[1] = sp;
}
template void d3_ComposeSkeleton<MemDirect>(ppu_context*);
template void d3_ComposeSkeleton<MemOverlay>(ppu_context*);
