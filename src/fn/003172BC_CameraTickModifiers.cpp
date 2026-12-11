// D3FN 003172BC CameraTickModifiers ret=r3 depth=2
// ACamera slot 0x3A4 (camera, arg) (1 caller): each set entry of its list (0x48C, count 0x490, read again after each
// call) gets 004E2988 (entry + 192, arg, f1 = its 0x214 * its 0x68, as the lifted fmuls computes it).
// r3 is left as the original leaves it: the camera with an empty list, else from the last entry: 004E2988's r3, or
// the entry's address in the list (list + index * 4) when it is not set.
// D3ALSO 004E2988
#include "cpu/decomp.h"
#include "d3/ppu_double.h"

template <class M> void d3_CameraTickModifiers(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3], arg = (uint32_t)ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    for (int32_t i = 0; i < (int32_t)M::r32(s + 0x490); i++) {
        const uint32_t list = M::r32(s + 0x48C);
        const uint32_t e = M::r32(list + (uint32_t)i * 4u);
        if (!e) {
            ctx->gpr[3] = (uint64_t)list + (uint32_t)i * 4u;
            continue;
        }
        ctx->fpr[1] = ppud::muls((double)d3_rf<M>(e + 0x214), (double)d3_rf<M>(e + 0x68));
        ctx->gpr[3] = e + 192;
        ctx->gpr[4] = arg;
        D3_CALL(M, ctx, 004E2988);
    }
    ctx->gpr[1] = sp;
}
template void d3_CameraTickModifiers<MemDirect>(ppu_context*);
template void d3_CameraTickModifiers<MemOverlay>(ppu_context*);
