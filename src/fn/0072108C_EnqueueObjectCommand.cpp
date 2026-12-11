// D3FN 0072108C EnqueueObjectCommand ret=none unused=r3 depth=2
// (object, value) (2 callers): with the rendering thread on (01A12A2C), a 12-byte command { vtable 016E268C, object,
// value } is put in its ring (01A12A10) through the ring's allocation context in the frame at 0x70 (000B4474, commit
// 000B4520); when the space before the ring's end is too small, a skip command { 01639F24, size } fills it first
// (000B44F4) and a second context at 0x7C takes the command. Without it the command runs here: the object's slot 0x74,
// its old 0xA4 (when another one) told slot 1, 0xA4 = value, slot 0x38.
// D3ALSO 000B4474 000B44F4 000B4520
#include "cpu/decomp.h"

template <class M> void d3_EnqueueObjectCommand(ppu_context* ctx)
{
    const uint32_t o = (uint32_t)ctx->gpr[3], v = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xA0);
    ctx->gpr[1] = fr;
    const auto put = [&](uint32_t at) {
        M::w32(at + 4, o);
        M::w32(at + 8, v);
        M::w32(at, 0x016E268C);
    };
    const auto alloc = [&](uint32_t ac) {
        ctx->gpr[3] = ac;
        ctx->gpr[4] = 0x01A12A10;
        ctx->gpr[5] = 12;
        D3_CALL(M, ctx, 000B4474);
    };
    if (M::r32(0x01A12A2C)) {
        const uint32_t ac = fr + 0x70;
        alloc(ac);
        const uint32_t start = M::r32(ac + 4), room = M::r32(ac + 8) - start;
        if (room < 12) {
            if (start) {
                M::w32(start + 4, room);
                M::w32(start, 0x01639F24);
            }
            ctx->gpr[3] = ac;
            D3_CALL(M, ctx, 000B44F4);
            const uint32_t ac2 = fr + 0x7C;
            alloc(ac2);
            const uint32_t at = M::r32(ac2 + 4);
            if (at) put(at);
            ctx->gpr[3] = ac2;
            D3_CALL(M, ctx, 000B4520);
        } else if (start) put(start);
        ctx->gpr[3] = ac;
        D3_CALL(M, ctx, 000B4520);
    } else {
        const auto vcall = [&](uint32_t obj, uint32_t slot) {
            const uint32_t code = M::r32(M::r32(M::r32(obj) + slot));
            ctx->gpr[3] = obj;
            ctx->gpr[4] = code;
            d3_icall<M>(ctx, code);
        };
        vcall(o, 0x74);
        const uint32_t old = M::r32(o + 0xA4);
        if (old != v && old) vcall(old, 4);
        M::w32(o + 0xA4, v);
        vcall(o, 0x38);
    }
    ctx->gpr[1] = sp;
}
template void d3_EnqueueObjectCommand<MemDirect>(ppu_context*);
template void d3_EnqueueObjectCommand<MemOverlay>(ppu_context*);
