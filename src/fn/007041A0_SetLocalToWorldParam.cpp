// D3FN 007041A0 SetLocalToWorldParam ret=r3,f1 depth=2
// (slot 0x14 of vtable 016CFE50) (parameter, shader, object, index, view): the object's 176-byte entry `index` (at
// 0xB0, or inline at the object), its matrix with the view's origin (0x250) added to the translation (PPC NaN steps),
// built in the frame at 0x70 and set as a vertex shader parameter through 008B4D64 on the shader's 0x2C (register: the
// parameter's halfword 0x14; count: its 0x16, at most 64, nothing when 0). First 00018EF0 (shader) unless the top bit
// of its 0x10 is set.
// r3 and f1 are left as the original leaves them: the shader's 0x2C and the new x of the translation, as 008B4D64
// leaves them when it is called (they are its first arguments).
// D3ALSO 008B4D64
#include "d3/ppc_fp.h"

template <class M> void d3_SetLocalToWorldParam(ppu_context* ctx)
{
    const uint32_t p = (uint32_t)ctx->gpr[3], sh = (uint32_t)ctx->gpr[4], o = (uint32_t)ctx->gpr[5];
    const uint32_t idx = (uint32_t)ctx->gpr[6], view = (uint32_t)ctx->gpr[7];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xF0);
    ctx->gpr[1] = sp;
    // (the original calls 00018EF0 (shader) here unless the top bit of its 0x10 is set: an empty function)
    uint32_t base = M::r32(o + 0xB0);
    if (!base) base = o;
    const uint32_t e = base + idx * 176u;
    const uint32_t target = M::r32(sh + 0x2C);
    for (uint32_t k = 0; k < 0x30; k += 4) M::w32(sp + 0x70 + k, M::r32(e + k));
    float x = 0;
    for (uint32_t k = 0; k < 12; k += 4) {
        const float v = fp::Ppc::add(d3_rf<M>(e + 0x30 + k), d3_rf<M>(view + 0x250 + k));
        if (!k) x = v;
        d3_wf<M>(sp + 0xA0 + k, v);
    }
    M::w32(sp + 0xAC, M::r32(e + 0x3C));
    const uint32_t n = M::r16(p + 0x16);
    ctx->gpr[3] = target;
    ctx->fpr[1] = x;
    if (n) {
        ctx->gpr[4] = 0;
        ctx->gpr[5] = M::r16(p + 0x14);
        ctx->gpr[6] = n < 64 ? n : 64;
        ctx->gpr[7] = (uint64_t)sp + 0x70;
        ctx->gpr[8] = ~0ull;
        D3_CALL(M, ctx, 008B4D64);
    }
    ctx->gpr[1] = entry;
}
template void d3_SetLocalToWorldParam<MemDirect>(ppu_context*);
template void d3_SetLocalToWorldParam<MemOverlay>(ppu_context*);
