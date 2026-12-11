// D3FN 005404A0 TickSkelControls ret=f1 unused=r3 depth=3
// USkeletalMeshComponent::TickSkelControls: TickSkelControl of every control of the animation tree. The plain one
// (005B45B8, USkelControlBase) is written here for a control with none of its three special flags.
#include "d3/v4.h"
#include "d3/vec3_exact.h"
// D3ALSO 005B45B8

namespace {
// 005B45B8, the part after the special flags: the strength goes on towards its target.
template <class M> inline void tick_plain(uint32_t control, uint32_t component, float dt)
{
    M::w32(control + 0x3C, component);
    const uint32_t tick = M::r32(component + 0x38C);
    if (M::r32(control + 0x80) != tick) {
        M::w32(control + 0x80, tick);
        M::w32(control + 0x7C, 0);
    }
    const float left = d3_rf<M>(control + 0x60);
    if (left <= d3_rf<M>(0x00089B90)) return;
    if (left > dt) {
        const float now = d3_rf<M>(control + 0x48);
        const float step = (d3_rf<M>(control + 0x5C) - now) / left;
        d3_wf<M>(control + 0x60, left - dt);
        d3_wf<M>(control + 0x48, d3v::fma1(step, dt, now));
    } else {
        const float target = d3_rf<M>(control + 0x5C);
        M::w32(control + 0x60, 0);
        d3_wf<M>(control + 0x48, target);
    }
}
}  // namespace

template <class M> void d3_TickSkelControls(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const float dt = (float)ctx->fpr[1];
    const uint32_t anim = M::r32(self + 0x1F0);
    if (!anim) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    uint32_t cls = M::r32(0x0199958C);
    if (!cls) {
        ctx->gpr[3] = 0x01634960;
        D3_CALL(M, ctx, 0026E1A8);
        M::w32(0x0199958C, (uint32_t)ctx->gpr[3]);
        D3_CALL(M, ctx, 0026E068);
        cls = M::r32(0x0199958C);
    }
    bool is_tree = !cls;
    for (uint32_t c = is_tree ? 0 : M::r32(anim + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) {
            is_tree = true;
            break;
        }
    const int32_t n = is_tree ? (int32_t)M::r32(self + 0x228) : 0;
    if constexpr (!M::overlay)
        if (n > 1) {                                        // the controls lie anywhere in memory
            const uint32_t list = M::r32(self + 0x224);
            for (int32_t i = 1; i < n && i < 16; i++) __builtin_prefetch(vm_base + M::r32(list + (uint32_t)i * 4) + 0x40);
        }
    for (int32_t i = 0; i < n; i++) {
        const uint32_t control = M::r32(M::r32(self + 0x224) + (uint32_t)i * 4);
        const uint32_t code = M::r32(M::r32(M::r32(control) + 0x138));
        if (code == 0x005B45B8 && !(M::r32(control + 0x58) & 0x41800000u)) {
            const float left = d3_rf<M>(control + 0x60);
            tick_plain<M>(control, self, dt);
            // f1 as 005B45B8 leaves it: the floor it stopped at, else the strength it wrote
            ctx->fpr[1] = left <= d3_rf<M>(0x00089B90) ? (double)d3_rf<M>(0x00089B90) : (double)d3_rf<M>(control + 0x48);
            continue;
        }
        ctx->gpr[3] = control;
        ctx->gpr[5] = self;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
template void d3_TickSkelControls<MemDirect>(ppu_context*);
template void d3_TickSkelControls<MemOverlay>(ppu_context*);
