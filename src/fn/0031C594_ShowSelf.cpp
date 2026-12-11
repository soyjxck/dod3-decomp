// D3FN 0031C594 ShowSelf ret=r3 depth=3
// AController::ShowSelf(this): asks every other controller of the world whether it sees this one's pawn, and tells the
// script of those that do (SeePlayer or SeeMonster). 0031C760 (is it worth asking?) is written in.
#include "cpu/decomp.h"
// D3ALSO 0031C760

namespace {
enum : uint32_t {
    kLevelInfoOwner = 0xD4,
    kPawn = 0x1CC,
    kPlayerReplicationInfo = 0x1D0,
    kNextController = 0x1D8,
    kControllerBits = 0x1DC,    // the top bit: a player
    kSightCounter = 0x30C,
    kShouldCheck = 0x0031C760,  // AController's slot 0x3C0
};

// 0031C760 AController::ShouldCheckVisibilityOf(c, other)
template <class M> inline bool should_check(uint32_t c, uint32_t other)
{
    const uint32_t bits = M::r32(c + kControllerBits);
    const bool player = M::r32(other + kControllerBits) >> 31;
    if (!(bits >> 31) && !player) return false;
    if (d3_rf<M>(c + kSightCounter) >= d3_rf<M>(0x0008B6F0)) return false;
    // does its state want to know?
    if (const uint32_t state = M::r32(c + 0x14))
        if (!(M::r32(state + 0x2C) & (player ? 0x00040000u : 0x00400000u))) return false;
    if (bits & 0x4000u) return true;
    if (const uint32_t game = M::r32(M::r32(c + kLevelInfoOwner) + 0x434))
        if (!(M::r32(game + 0x1C8) & 0x20000000u)) return true;
    const uint32_t mine = M::r32(c + kPlayerReplicationInfo);       // one team does not look for its own
    if (!mine) return true;
    const uint32_t team = M::r32(mine + 0x1F4);
    if (!team) return true;
    const uint32_t its = M::r32(other + kPlayerReplicationInfo);
    if (!its) return true;
    return M::r32(its + 0x1F4) != team;
}
}  // namespace

template <class M> void d3_ShowSelf(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    if (!M::r32(self + kPawn)) {
        ctx->gpr[3] = 0;    // r3 as the original leaves it: the pawn it read, 0
        return;
    }
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fp = (uint32_t)sp - 0xA0;
    ctx->gpr[1] = fp;
    ctx->gpr[3] = M::r32(0x0199B880);
    D3_CALL(M, ctx, 006455FC);
    for (uint32_t c = (uint32_t)ctx->gpr[3]; c; c = M::r32(c + kNextController)) {
        if (c == self) continue;
        const uint32_t code = M::r32(M::r32(M::r32(c) + 0x3C0));
        if (code == kShouldCheck) {
            if (!should_check<M>(c, self)) {
                ctx->gpr[3] = 0;    // 0031C760's answer, as the original leaves it in r3
                continue;
            }
        } else {
            ctx->gpr[3] = c;
            ctx->gpr[4] = self;
            d3_icall<M>(ctx, code);
            if (!(uint32_t)ctx->gpr[3]) continue;
        }
        ctx->gpr[3] = c;
        ctx->gpr[4] = M::r32(self + kPawn);
        ctx->gpr[5] = 1;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(c) + 0x3C4)));
        if (!(uint32_t)ctx->gpr[3]) continue;
        const bool player = M::r32(self + kControllerBits) >> 31;
        if (const uint32_t state = M::r32(c + 0x14))
            if (!(M::r32(state + 0x2C) & (player ? 0x00040000u : 0x00400000u))) {
                ctx->gpr[3] = 0;    // the state's bit it tested, as the original leaves it in r3
                continue;
            }
        const uint32_t name = player ? 0x01A1694C : 0x01A16944, params = fp + (player ? 116 : 112);
        M::w32(params, M::r32(self + kPawn));
        ctx->gpr[3] = c;
        ctx->gpr[4] = M::r64(name);
        ctx->gpr[5] = 0;
        D3_CALL(M, ctx, 000C8ED4);
        ctx->gpr[4] = (uint32_t)ctx->gpr[3];
        ctx->gpr[5] = params;
        ctx->gpr[6] = 0;
        ctx->gpr[3] = c;
        d3_icall<M>(ctx, M::r32(M::r32(M::r32(c) + 0x100)));
    }
    ctx->gpr[1] = sp;
}
template void d3_ShowSelf<MemDirect>(ppu_context*);
template void d3_ShowSelf<MemOverlay>(ppu_context*);
