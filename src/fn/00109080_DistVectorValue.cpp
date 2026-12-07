// D3FN 00109080 DistVectorValue ret=none depth=3
// FRawDistributionVector::GetValue(out, self, time, -, extreme, random stream): the distribution object's own GetValue
// (its vtable's slot 0x12C) when it has one, else the value out of the table (00105C90, written in here: its one
// caller). The table's op: 1 linearly between the two entries around the time (distribution_table.h); 2 and 3 to
// 00105160 and 00105890 as the original; 4 nothing; any other a 0 in x. Called by 66 particle modules.
#include "d3/distribution_table.h"

namespace {
enum : uint32_t {
    kFrame = 0x90,      // this function's frame
    kTableFrame = 0x80, // 00105C90's
    kVecOut = 0x7C,     // where the object's GetValue writes, in this frame
    kTableOut = 0x70,   // where the table's value is made, in this frame
    kGetValueSlot = 0x12C,
};
}  // namespace

template <class M> void d3_DistVectorValue(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], self = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t frame = (uint32_t)sp - kFrame;
    const uint32_t object = M::r32(self + kRawDistribution);
    if (object) {
        const uint32_t code = M::r32(M::r32(M::r32(object) + kGetValueSlot));   // the descriptor's code word
        ctx->gpr[1] = frame;
        ctx->gpr[3] = frame + kVecOut;
        ctx->gpr[4] = object;
        ctx->gpr[5] = code;   // as the original leaves it
        d3_icall<M>(ctx, code);
        ctx->gpr[1] = sp;
        for (uint32_t k = 0; k < 12; k += 4) d3_wf<M>(out + k, d3_rf<M>(frame + kVecOut + k));
        return;
    }
    const uint32_t op = M::r8(self + kRawOp);
    if (op == 1) {   // the common one: no call, the value straight to out
        d3p_table t;
        d3p_load<M>(t, self);
        const d3p_v4 v = w3at::value3<M>(t, (float)ctx->fpr[1]);
        d3_wf<M>(out, d3p_x(v));
        d3_wf<M>(out + 4, d3p_y(v));
        d3_wf<M>(out + 8, d3p_z(v));
        return;
    }
    // the rest as 00105C90 does it, into this frame's slot, then copied out (op 4 writes nothing there, and any other
    // op only x: the rest of the copy is what the slot held)
    const uint32_t slot = frame + kTableOut;
    if (op == 2 || op == 3) {
        const uint64_t r7 = ctx->gpr[7], r8 = ctx->gpr[8];
        ctx->gpr[1] = frame - kTableFrame;
        ctx->gpr[3] = self;
        ctx->gpr[4] = op;
        ctx->gpr[5] = slot;
        ctx->gpr[6] = op == 2 ? r8 : r7;   // 00105C90 moves r7 to r6 before 00105160
        ctx->gpr[7] = r8;
        if (op == 2) D3_CALL(M, ctx, 00105160);
        else D3_CALL(M, ctx, 00105890);
        ctx->gpr[1] = sp;
    } else if (op != 4) {
        M::w32(slot, 0);
    }
    for (uint32_t k = 0; k < 12; k += 4) d3_wf<M>(out + k, d3_rf<M>(slot + k));
}
template void d3_DistVectorValue<MemDirect>(ppu_context*);
template void d3_DistVectorValue<MemOverlay>(ppu_context*);
