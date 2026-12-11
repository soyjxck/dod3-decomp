// D3FN 00379378 AudioDeviceUpdate ret=r3 depth=2
// UAudioDevice::Update (slot 0x13C) (device, game ticking): the frame count (0xF0, 64 bits) on; 00375020 (device,
// ticking), 00379150 (0x224), 00376828 and 00376F48 (device); each component of 0x88 (count 0x8C) whose slot 0x1C says
// so gets its slot 0x14; then the wave instances gathered into an array in the frame at 0x70 (002A3AF0 (device, &array,
// ticking) gives the first to start), 003751A8 (device, &array, first), 00375428 (device, &array, first, ticking); the
// two low bits of 01A15C44 cleared and the array's storage freed (00010230). r3: 0 without storage, else 00010230's.
// D3ALSO 00375020 00379150 00376828 00376F48 002A3AF0 003751A8 00375428 00010230
#include "cpu/decomp.h"

template <class M> void d3_AudioDeviceUpdate(ppu_context* ctx)
{
    const uint32_t d = (uint32_t)ctx->gpr[3];
    const uint64_t tick = ctx->gpr[4];
    const uint64_t sp = ctx->gpr[1];
    const uint32_t fr = (uint32_t)(sp - 0xB0), arr = fr + 0x70;
    M::w64(d + 0xF0, M::r64(d + 0xF0) + 1);
    ctx->gpr[1] = fr;
    D3_CALL(M, ctx, 00375020);
    ctx->gpr[3] = M::r32(d + 0x224);
    D3_CALL(M, ctx, 00379150);
    ctx->gpr[3] = d;
    D3_CALL(M, ctx, 00376828);
    ctx->gpr[3] = d;
    D3_CALL(M, ctx, 00376F48);
    for (uint32_t i = 0; (int32_t)i < (int32_t)M::r32(d + 0x8C); i++) {
        uint32_t o = M::r32(M::r32(d + 0x88) + i * 4u);
        uint32_t code = M::r32(M::r32(M::r32(o) + 0x1C));
        ctx->gpr[3] = o;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
        if (!(uint32_t)ctx->gpr[3]) continue;
        o = M::r32(M::r32(d + 0x88) + i * 4u);
        code = M::r32(M::r32(M::r32(o) + 0x14));
        ctx->gpr[3] = o;
        ctx->gpr[4] = code;
        d3_icall<M>(ctx, code);
    }
    M::w32(arr, 0);
    M::w32(arr + 4, 0);
    M::w32(arr + 8, 0);
    ctx->gpr[3] = d;
    ctx->gpr[4] = arr;
    ctx->gpr[5] = tick;
    D3_CALL(M, ctx, 002A3AF0);
    const uint64_t first = ctx->gpr[3];
    ctx->gpr[3] = d;
    ctx->gpr[4] = arr;
    ctx->gpr[5] = first;
    D3_CALL(M, ctx, 003751A8);
    ctx->gpr[3] = d;
    ctx->gpr[4] = arr;
    ctx->gpr[5] = first;
    ctx->gpr[6] = tick;
    D3_CALL(M, ctx, 00375428);
    M::w32(0x01A15C44, M::r32(0x01A15C44) & ~3u);
    const uint32_t data = M::r32(arr);
    ctx->gpr[3] = data;
    if (data) {
        M::w32(arr + 4, 0);
        M::w32(arr + 8, 0);
        D3_CALL(M, ctx, 00010230);
    }
    ctx->gpr[1] = sp;
}
template void d3_AudioDeviceUpdate<MemDirect>(ppu_context*);
template void d3_AudioDeviceUpdate<MemOverlay>(ppu_context*);
