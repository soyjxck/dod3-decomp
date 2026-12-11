// D3FN 0056DE28 SequenceUpdate ret=r3,f1,v2 depth=3
// USequence::UpdateOp: the level scripts' sequences, each with the sequences inside it. Nearly all of them have nothing to
// do, so 0056CA50 (which runs the operations) is only called when there is something for it, and a sequence inside is a
// plain call. One with events still to register goes to the lifted body.
//   USequence: +40 the sequence it is in, +BC TArray of running operations, +C8 TArray of sequences, +D4 TArray of events
//   to register, +E0 TArray of operations that start later, +EC TArray of queued ones, +F8 bit 31: is it on
#include "d3/v4.h"
D3_LIFTED_DECL(0056DE28);

namespace {
// 0056DDD0: it and all it is in are on
template <class M> inline bool enabled(uint32_t s)
{
    for (; s; s = M::r32(s + 0x40))
        if (!(M::r32(s + 0xF8) >> 31)) return false;
    return true;
}
template <class M> inline void fetch(uint32_t list, int32_t i, int32_t n)
{
    if constexpr (!M::overlay)
        if (i < n) {
            const uint8_t* s = vm_base + M::r32(list + (uint32_t)i * 4);
            __builtin_prefetch(s);
            __builtin_prefetch(s + 0x40);
            __builtin_prefetch(s + 0xC0);
            __builtin_prefetch(s + 0xF8);
        }
}
template <class M> void update(ppu_context* ctx, uint32_t self, double dt, uint64_t sp)
{
    ctx->gpr[1] = sp;
    if ((int32_t)M::r32(self + 0xD8) > 0) {
        ctx->gpr[3] = self;
        ctx->fpr[1] = dt;
        D3_LIFTED(M, ctx, 0056DE28);
        return;
    }
    ctx->fpr[1] = dt;       // f1 as the original leaves it unless a call below changes it (0056DDD0 and an idle 0056CA50 keep it)
    if (!enabled<M>(self)) return;
    const uint64_t inner = sp - 0xA0;
    ctx->gpr[1] = inner;
    if ((int32_t)M::r32(self + 0xE4) > 0 || (int32_t)M::r32(self + 0xF0) > 0 || (int32_t)M::r32(self + 0xC0) > 0) {
        ctx->gpr[3] = self;
        ctx->gpr[5] = 0;
        ctx->fpr[1] = dt;
        D3_CALL(M, ctx, 0056CA50);
    }
    for (int32_t i = 0;; i++) {
        const int32_t n = (int32_t)M::r32(self + 0xCC);
        if (i >= n) break;
        const uint32_t list = M::r32(self + 0xC8), child = M::r32(list + (uint32_t)i * 4);
        if (!child) {                                       // taken out of the list
            const uint32_t at = list + (uint32_t)i * 4, after = (uint32_t)(n - i - 1);
            if (after) M::move(at, at + 4, after * 4);
            const uint32_t left = M::r32(self + 0xCC) - 1, room = M::r32(self + 0xD0);
            ctx->gpr[3] = (uint64_t)(int64_t)(int32_t)left;
            ctx->gpr[4] = (uint64_t)(int64_t)(int32_t)room;
            ctx->gpr[5] = 4;
            M::w32(self + 0xCC, left);
            D3_CALL(M, ctx, 00010390);
            const uint32_t now = (uint32_t)ctx->gpr[3];
            if (now != M::r32(self + 0xD0)) {
                const uint32_t data = M::r32(self + 0xC8);
                M::w32(self + 0xD0, now);
                if (data | now) {
                    ctx->gpr[3] = data;
                    ctx->gpr[4] = now << 2;
                    ctx->gpr[5] = 8;
                    D3_CALL(M, ctx, 0001028C);
                    M::w32(self + 0xC8, (uint32_t)ctx->gpr[3]);
                }
            }
            i--;
            continue;
        }
        fetch<M>(list, i + 2, n);
        const uint32_t code = M::r32(M::r32(M::r32(child) + 0x174));
        if (code == 0x0056DE28) {
            update<M>(ctx, child, dt, inner);
            ctx->gpr[1] = inner;
            continue;
        }
        ctx->gpr[3] = child;
        ctx->fpr[1] = dt;
        d3_icall<M>(ctx, code);
    }
    ctx->gpr[1] = sp;
}
}  // namespace

template <class M> void d3_SequenceUpdate(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    update<M>(ctx, (uint32_t)ctx->gpr[3], ctx->fpr[1], sp);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = 0;
}
template void d3_SequenceUpdate<MemDirect>(ppu_context*);
template void d3_SequenceUpdate<MemOverlay>(ppu_context*);
