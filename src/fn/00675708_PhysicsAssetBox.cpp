// D3FN 00675708 PhysicsAssetBox ret=none unused=r3,f1 depth=3
// UPhysicsAsset's box around a skeletal mesh component: for each physics body, the bone's place, then the box around the
// body's shapes there. The bone's lookup (004CB194, 004C32C4), its matrix (004CAB78), and the shapes' boxes (005ECC78
// with 005ECB70, 005EC8E0, 005EC758, 005E9370, 00104450) are written into it. When the component wants all bodies and
// not only the asset's list, the original makes an array for it: those calls go to the lifted body.
#include "d3/body_boxes.h"
#include "d3/gcm.h"

D3_LIFTED_DECL(00675708);

template <class M> void d3_PhysicsAssetBox(ppu_context* ctx)
{
    using namespace d3b;
    const uint32_t out = (uint32_t)ctx->gpr[3], asset = (uint32_t)ctx->gpr[4], comp = (uint32_t)ctx->gpr[5];
    const uint32_t frame = (uint32_t)ctx->gpr[1] - 0x210;
    const float by = d3_rf<M>(comp + 0x1B8);
    float s[3];
    for (int i = 0; i < 3; i++) s[i] = d3_rf<M>(comp + 0x1BC + (uint32_t)i * 4) * by;
    if (const uint32_t owner = M::r32(comp + 0x4C)) {
        const float o = d3_rf<M>(owner + 0x6C);
        for (int i = 0; i < 3; i++) s[i] = s[i] * (d3_rf<M>(owner + 0x70 + (uint32_t)i * 4) * o);
    }
    Box all = {{0, 0, 0, 0}, {0, 0, 0, 0}, false};
    const float near_enough = d3_rf<M>(0x006756F8);
    if (!(fabsf(s[0] - s[1]) >= near_enough) && !(fabsf(s[1] - s[2]) >= near_enough)) {
        if (M::r32(comp + 0x3A8) >> 27 & 1) return D3_LIFTED(M, ctx, 00675708);
        const int32_t count = (int32_t)M::r32(asset + 0x88);
        if (count > 0) {
            const uint32_t list = M::r32(asset + 0x84), bodies = M::r32(asset + 0x3C);
            const V4 one = v4_ldsplat<M>(0x00675700), tiny = v4_ldsplat<M>(0x006756FC), half = v4_ldsplat<M>(0x00675704);
            M44 world;
            V4u wm = {0, 0, 0, 0};
            uint32_t mesh = 0;
            bool have_world = false;
            /* Sixteen bodies at a time, in steps, so that what the later steps read is on its way from memory by then. */
            for (int32_t first = 0; first < count; first += 16) {
                const int32_t n = count - first < 16 ? count - first : 16;
                uint32_t body[16], atom[16];
                int32_t bone[16];
                for (int32_t i = 0; i < n; i++) {
                    body[i] = M::r32(bodies + M::r32(list + (uint32_t)(first + i) * 4) * 4);
                    if constexpr (!M::overlay) __builtin_prefetch(M::at(body[i] + 0x48));
                    if constexpr (!M::overlay) __builtin_prefetch(M::at(body[i] + 0x88));
                }
                for (int32_t i = 0; i < n; i++) {
                    bone[i] = -1;
                    const uint64_t name = (uint64_t)M::r32(body[i] + 0x84) << 32 | M::r32(body[i] + 0x88);
                    if (!name) continue;
                    if (!mesh && !(mesh = M::r32(comp + 0x1E4))) continue;
                    bone[i] = find_bone<M>(mesh, name);
                    if (bone[i] == -1) continue;
                    atom[i] = bone_atom<M>(comp, (uint32_t)bone[i]);
                    if constexpr (!M::overlay) {
                        const uint32_t boxes = M::r32(body[i] + 0x48 + 0xC);
                        __builtin_prefetch(M::at(atom[i]));
                        __builtin_prefetch(M::at(boxes));
                        __builtin_prefetch(M::at(boxes + 0x4F));
                    }
                }
                for (int32_t i = 0; i < n; i++) {
                    if (bone[i] == -1) continue;
                    M44 m;
                    if (atom[i]) {
                        if (!have_world) {
                            have_world = true;
                            for (uint32_t r = 0; r < 4; r++) world.r[r] = v4_ld<M>(comp + 0x90 + r * 16);
                            wm = (V4u)v4_ld<M>(0x01A57110);
                        }
                        m = bone_matrix<M>(atom[i], world, wm);
                    } else {
                        for (uint32_t r = 0; r < 4; r++) m.r[r] = v4_ld<M>(0x01A0C4C0 + r * 16);
                    }
                    if (fabsf(det3(m)) <= near_enough) continue;
                    unit_axes(m, one, tiny, half);
                    join(all, shapes_box<M>(body[i] + 0x48, m, s));
                }
            }
        }
    }
    if (!all.valid) {
        all.lo = all.hi = (V4){d3_rf<M>(comp + 0xC0), d3_rf<M>(comp + 0xC4), d3_rf<M>(comp + 0xC8), 0};
        all.valid = true;
    }
    store_box<M>(out, all, frame + 0xE0);
}
template void d3_PhysicsAssetBox<MemDirect>(ppu_context*);
template void d3_PhysicsAssetBox<MemOverlay>(ppu_context*);
