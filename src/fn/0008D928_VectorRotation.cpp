// D3FN 0008D928 vector_rotation ret=f1 unused=r3 depth=3
// FVector's Rotation: the pitch and yaw of a direction (r4), as 65536ths of a turn, in a rotator (r3); no roll.
#include "d3/angle.h"

D3_LIFTED_DECL(0008D928);

template <class M> void d3_vector_rotation(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], in = (uint32_t)ctx->gpr[4];
    const float x = d3_rf<M>(in), y = d3_rf<M>(in + 4), z = d3_rf<M>(in + 8);
    if (angle::ordinary(x) && angle::ordinary(y) && angle::ordinary(z)) {
        const float flat = __builtin_sqrtf(angle::fma1(x, x, y * y));
        if (angle::ordinary(flat)) {
            const float turn = d3_rf<M>(0x0008D918);
            const uint64_t w = M::r64(0x0008D920);
            double k;
            memcpy(&k, &w, 8);
            float yaw = (float)((double)(angle::atan2<M>(y, x) * turn) * k), pitch = (float)((double)(angle::atan2<M>(z, flat) * turn) * k);
            if (angle::ordinary(yaw) && angle::ordinary(pitch) && angle::round<M>(yaw) && angle::round<M>(pitch)) {
                M::w32(out + 8, 0);
                M::w32(out, angle::to_int(pitch));
                M::w32(out + 4, angle::to_int(yaw));
                // f1 as the original leaves it: the pitch's fctiwz, the whole number sign-extended in the register's bits
                const int64_t f1_bits = (int32_t)angle::to_int(pitch);
                memcpy(&ctx->fpr[1], &f1_bits, 8);
                return;
            }
        }
    }
    D3_LIFTED(M, ctx, 0008D928);
}
template void d3_vector_rotation<MemDirect>(ppu_context*);
template void d3_vector_rotation<MemOverlay>(ppu_context*);
