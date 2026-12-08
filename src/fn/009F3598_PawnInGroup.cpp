// D3FN 009F3598 PawnInGroup ret=r3 depth=2 state=wip
// (self, pawn): does the pawn belong with self? Not when there is no pawn or its name (0xE4) is None. Yes when it is an
// ASqex03GamePawn whose flag word at 0x520 has bit 9 (for any other the original reads the word at guest 0x520, and so
// does this). Otherwise yes when one of self's pawns (the array at 0xB4, count 0xB8) has the same name at 0xB8.
// The original makes FName("") each call (0007F0EC): None, 0, once the name table is made. Before that, and before
// ASqex03GamePawn's class is made, the lifted body does it all.
// D3ALSO 0007F0EC 0004F930
#include "d3/gcm.h"
D3_LIFTED_DECL(009F3598);

namespace {
enum : uint32_t { kNamesReady = 0x01990CB8, kPawnClass = 0x019A72B8 };
}

template <class M> void d3_PawnInGroup(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3], pawn = (uint32_t)ctx->gpr[4];
    if (!pawn) {
        ctx->gpr[3] = 0;
        return;
    }
    if (__builtin_expect(!M::r32(kNamesReady), 0)) return D3_LIFTED(M, ctx, 009F3598);
    const uint64_t name = M::r64(pawn + 0xE4);
    if (!name) {
        ctx->gpr[3] = 0;
        return;
    }
    const uint32_t cls = M::r32(kPawnClass);
    if (__builtin_expect(!cls, 0)) return D3_LIFTED(M, ctx, 009F3598);
    uint32_t it = 0;
    for (uint32_t c = M::r32(pawn + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) {
            it = pawn;
            break;
        }
    if (M::r32(it + 0x520) >> 9 & 1) {
        ctx->gpr[3] = 1;
        return;
    }
    for (int32_t i = 0; i < (int32_t)M::r32(self + 0xB8); i++)
        if (M::r64(M::r32(M::r32(self + 0xB4) + 4u * (uint32_t)i) + 0xB8) == M::r64(pawn + 0xE4)) {
            ctx->gpr[3] = 1;
            return;
        }
    ctx->gpr[3] = 0;
}
template void d3_PawnInGroup<MemDirect>(ppu_context*);
template void d3_PawnInGroup<MemOverlay>(ppu_context*);
