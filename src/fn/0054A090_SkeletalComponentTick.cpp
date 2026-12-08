// D3FN 0054A090 SkeletalComponentTick ret=none unused=r3,f1,v2 depth=2 state=wip
// Out of the game's build since the Windows check of the 0.7.3 snapshot (2026-12-06): in Ch.3 Verse 6 Part 1, for one
// component, 9,658 of 407,353 compared calls left another word in the render thread's command memory than the lifted
// body (0 there; here 1, or the component's address when every function is checked). The words around it look like
// stale stack contents copied into a queued command (a code address, floats): most likely something this function
// calls reads stack bytes nobody wrote, and this body leaves other bytes on the stack than the lifted one does (it makes
// fewer calls: 005E54E8 and the owner's matrix are worked out here). Whether the render thread uses the word is not known.
// USkeletalMeshComponent::Tick(DeltaTime): was it drawn lately; the animation tree's tick (5405E8, 5404A0); cloth and
// soft bodies; its transform when the owner moved; then the pose (52D790), the physics bodies (68CFD0), and the render
// side told. All the work is in what it calls; here are the decisions.
#include "d3/world_info.h"
#include "d3/owner_matrix.h"

namespace {
enum : uint32_t {
    kEngine = 0x0199B880,
    kFloats = 0x002E0060,           // 1, 0
    kIdentity = 0x01A0C4C0,
};
inline uint32_t bit(uint32_t v, int n) { return v >> n & 1; }

// 005E54E8(engine, 0): the world's information
template <class M> inline uint32_t world_info() { return M::r32(M::r32(M::r32(M::r32(kEngine) + 0x50) + 0x3C)); }

// Was the component drawn within the last `span` seconds? (bit 19 of +0x3BC)
template <class M> inline bool drawn_lately(double last, float span)
{
    return !(last <= (double)(d3_rf<M>(world_info<M>() + 0x3C8) - span));
}
}  // namespace

template <class M> void d3_SkeletalComponentTick(ppu_context* ctx)
{
    const uint32_t comp = (uint32_t)ctx->gpr[3];
    const uint64_t entry = ctx->gpr[1], sp = entry - 0x210;
    const uint32_t frame = (uint32_t)sp;
    ctx->gpr[1] = sp;
    const float one = d3_rf<M>(kFloats);
    const uint32_t owner0 = M::r32(comp + 0x4C);
    const float last = d3_rf<M>(comp + 0x1D0);
    const float dt = (float)(ctx->fpr[1] * (double)(owner0 ? d3_rf<M>(owner0 + 0x8C) : one));
    const auto call1 = [&] { ctx->gpr[3] = comp; };

    const bool lately = drawn_lately<M>(last, one);
    M::w32(comp + 0x3BC, (M::r32(comp + 0x3BC) & ~0x00080000u) | (lately ? 0x00080000u : 0));
    const uint32_t runs = world_begun_play<M>(M::r32(kEngine));   // 00645288, done in place
    if (bit(M::r32(comp + 0x50), 31) && M::r32(comp + 0x1F0) && runs && !M::r32(comp + 0x370)) {
        if (bit(M::r32(comp + 0x3BC), 19) || bit(M::r32(comp + 0x3A8), 24)) {
            call1();
            ctx->fpr[1] = dt;
            D3_CALL(M, ctx, 005405E8);
        }
        call1();
        ctx->fpr[1] = dt;
        D3_CALL(M, ctx, 005404A0);
    }
    if (M::r32(comp + 0x454)) {                           // cloth
        const uint32_t flags = M::r32(comp + 0x3BC);
        if (bit(flags, 28)) {
            const bool moves = bit(flags, 19) && d3_rf<M>(comp + 0x418) > d3_rf<M>(kFloats + 4);
            if (moves == (bool)bit(flags, 29)) {
                call1();
                ctx->gpr[4] = !moves;
                D3_CALL(M, ctx, 00687BD8);
            }
        }
        if (!bit(M::r32(comp + 0x3BC), 29)) {
            call1();
            ctx->fpr[1] = dt;
            D3_CALL(M, ctx, 0068F1C0);
        }
    }
    if (M::r32(comp + 0x50C)) {                           // soft body
        const uint32_t flags = M::r32(comp + 0x53C);
        if (bit(flags, 30)) {
            const uint32_t drawn = bit(M::r32(comp + 0x3BC), 19);
            if (drawn == bit(flags, 31)) {
                call1();
                ctx->gpr[4] = !drawn;
                D3_CALL(M, ctx, 00684F0C);
            }
        }
    }
    const bool moved = bit(M::r32(comp + 0x50), 28);
    bool bodies = false;
    if (!M::r32(comp + 0x398) && M::r32(comp + 0x234)) {
        const uint32_t flags = M::r32(comp + 0x3A8);
        bodies = bit(flags, 12) && !bit(flags, 23);
    }
    const uint32_t matrix = frame + 0x70;
    M::move(matrix, kIdentity, 64);
    if (moved) {
        if (const uint32_t owner = M::r32(comp + 0x4C)) {
            if (const uint32_t based_on = M::r32(comp + 0x1E8)) {
                ctx->gpr[3] = frame + 0xB0;
                ctx->gpr[4] = based_on;
                ctx->gpr[5] = comp;
                D3_CALL(M, ctx, 005445D8);
                M::move(matrix, frame + 0xB0, 64);
            } else d3em::owner_matrix<M>(owner, matrix, kFloats);
            uint32_t code = M::r32(M::r32(M::r32(comp) + 0x128));
            call1();
            ctx->gpr[4] = matrix;
            d3_icall<M>(ctx, code);
            code = M::r32(M::r32(M::r32(comp) + 0x1F8));
            call1();
            d3_icall<M>(ctx, code);
        }
    }
    call1();
    D3_CALL(M, ctx, 0053C590);
    const bool wanted = (uint32_t)ctx->gpr[3] != 0;
    {
        const uint32_t owner = M::r32(comp + 0x4C), vtable = M::r32(comp);
        uint32_t ticks = 0;
        if (owner && M::r8(owner + 0x90) == 10 && (M::r32(comp + 0x150) || M::r32(comp + 0x234))) {
            const uint32_t code = M::r32(M::r32(vtable + 0x1D4));
            call1();
            ctx->gpr[4] = 0;
            d3_icall<M>(ctx, code);
            if (!(uint32_t)ctx->gpr[3]) ticks = M::r32(comp + 0x3A4) + 1;
        }
        M::w32(comp + 0x3A4, ticks);
    }
    for (int32_t i = 0; i < (int32_t)M::r32(comp + 0x3D0); i++)
        if (bit(M::r32(M::r32(comp + 0x3CC) + (uint32_t)i * 24 + 0xC), 31)) {
            call1();
            ctx->gpr[4] = (uint64_t)(int64_t)i;
            D3_CALL(M, ctx, 00544CAC);
        }
    bool pose = wanted;
    if (bit(M::r32(comp + 0x3BC), 19) || bit(M::r32(comp + 0x3A8), 26)) pose = !M::r32(comp + 0x368) || !M::r32(comp + 0x36C) || wanted;
    if (pose) {
        const uint32_t follows = M::r32(comp + 0x29C);
        if (!follows && !M::r32(comp + 0x370)) {
            call1();
            ctx->fpr[1] = dt;
            ctx->gpr[5] = 1;
            D3_CALL(M, ctx, 0052D790);
        } else if (bit(M::r32(comp + 0x3AC), 27) && M::r32(comp + 0x1E4) && follows) {
            const double seen = d3_rf<M>(comp + 0x1D0);
            const float now = d3_rf<M>(world_info<M>() + 0x3C8) - one;
            const uint32_t flags = M::r32(comp + 0x3BC), other = M::r32(comp + 0x3A8), max = M::r32(comp + 0x2D8), data = M::r32(comp + 0x2D0);
            const bool drawn = !(seen <= (double)now);
            M::w32(comp + 0x3BC, (flags & ~0x00080000u) | (drawn ? 0x00080000u : 0));
            if (drawn || bit(other, 26)) {
                call1();
                D3_CALL(M, ctx, 0052C694);
            } else {
                M::w32(comp + 0x2D4, 0);
                if (max) {
                    M::w32(comp + 0x2D8, 0);
                    if (data) {
                        ctx->gpr[3] = data;
                        ctx->gpr[4] = 0;
                        ctx->gpr[5] = 8;
                        D3_CALL(M, ctx, 0001028C);
                        M::w32(comp + 0x2D0, (uint32_t)ctx->gpr[3]);
                    }
                }
                const uint32_t max2 = M::r32(comp + 0x2E4);
                M::w32(comp + 0x2E0, 0);
                if (max2) {
                    const uint32_t data2 = M::r32(comp + 0x2DC);
                    M::w32(comp + 0x2E4, 0);
                    if (data2) {
                        ctx->gpr[3] = data2;
                        ctx->gpr[4] = 0;
                        ctx->gpr[5] = 8;
                        D3_CALL(M, ctx, 0001028C);
                        M::w32(comp + 0x2DC, (uint32_t)ctx->gpr[3]);
                    }
                }
            }
        }
        if (bit(M::r32(comp + 0x3A8), 8)) {
            call1();
            if (moved && M::r32(comp + 0x4C)) {
                ctx->gpr[4] = matrix;
                D3_CALL(M, ctx, 002CDBDC);
            } else D3_CALL(M, ctx, 002CDC50);
            const uint32_t code = M::r32(M::r32(M::r32(comp) + 0x140));
            call1();
            d3_icall<M>(ctx, code);
        } else {
            call1();
            D3_CALL(M, ctx, 002CE184);
        }
    }
    M::w32(comp + 0x36C, M::r32(comp + 0x368));
    if (bodies) {
        call1();
        ctx->gpr[4] = comp + 0x90;
        ctx->gpr[5] = 0;
        ctx->gpr[6] = 0;
        D3_CALL(M, ctx, 0068CFD0);
    }
    call1();
    D3_CALL(M, ctx, 00687428);
    ctx->gpr[1] = entry;
}
template void d3_SkeletalComponentTick<MemDirect>(ppu_context*);
template void d3_SkeletalComponentTick<MemOverlay>(ppu_context*);
