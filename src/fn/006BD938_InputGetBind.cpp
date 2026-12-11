// D3FN 006BD938 InputGetBind ret=r3 depth=2
// UInput slot 0x144 (out string, input, &key): the command of the last binding (0x78, 24-byte entries: name 0, command
// FString 8, flags 0x14; count 0x7C) for the key whose modifier flags fit the pressed keys (0x84, names; count 0x88):
// Control/Shift/Alt (flags 0x80000000/0x40000000/0x20000000) need one of the kept names 01A17518/01A17520,
// 01A17508/01A17510 or 01A17528/01A17530 pressed, and the Ignore ones (0x10000000/0x08000000/0x04000000) need them
// not pressed. The command is copied (TCHARs of 2 bytes, APP_REALLOC alignment 8, then as memcpy does); no binding
// gives an empty string.
// r3 is left as the original leaves it: 0, or the new buffer once a command is copied; with no fitting binding its
// last value (1 for one of the key whose modifiers did not fit, the key's name, or with no bindings what the last
// pressed-key scan left: an index, a name or the count).
// D3ALSO 0001028C
#include "cpu/decomp.h"

template <class M> void d3_InputGetBind(ppu_context* ctx)
{
    const uint32_t out = (uint32_t)ctx->gpr[3], in = (uint32_t)ctx->gpr[4], key = (uint32_t)ctx->gpr[5];
    const uint32_t nkeys = M::r32(in + 0x88), keys = M::r32(in + 0x84), end = keys + (nkeys << 3);
    uint64_t r3 = nkeys;   // what the original's r3 last held
    const auto pressed = [&](uint32_t a, uint32_t b) {
        const uint32_t names[2] = {a, b};
        for (const uint32_t at : names) {
            const uint64_t n = M::r64(at);
            for (uint32_t p = keys; p < end; p += 8) {
                r3 = M::r64(p);
                if (r3 == n) {
                    r3 = (uint64_t)(int64_t)((int32_t)(p - keys) >> 3);
                    return true;
                }
            }
        }
        return false;
    };
    const bool ctrl = pressed(0x01A17518, 0x01A17520), shift = pressed(0x01A17508, 0x01A17510);
    const bool alt = pressed(0x01A17528, 0x01A17530);
    for (int32_t i = (int32_t)M::r32(in + 0x7C) - 1; i >= 0; i--) {
        const uint32_t b = M::r32(in + 0x78) + (uint32_t)i * 24u;
        r3 = M::r64(key);
        if (M::r64(b) != r3) continue;
        const uint32_t f = M::r32(b + 0x14);
        r3 = 1;   // the modifier bit that does not fit, when one does not
        if ((f >> 31 & 1) && !ctrl) continue;
        if ((f >> 30 & 1) && !shift) continue;
        if ((f >> 29 & 1) && !alt) continue;
        if ((f >> 28 & 1) && ctrl) continue;
        if ((f >> 27 & 1) && shift) continue;
        if ((f >> 26 & 1) && alt) continue;
        const uint32_t n = M::r32(b + 0xC);
        M::w32(out, 0);
        M::w32(out + 4, n);
        M::w32(out + 8, n);
        if (!n) {
            ctx->gpr[3] = 0;
            return;
        }
        const uint64_t sp = ctx->gpr[1];
        ctx->gpr[1] = sp - 0x90;
        ctx->gpr[3] = 0;
        ctx->gpr[4] = n << 1;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = sp;
        const uint32_t d = (uint32_t)ctx->gpr[3];
        M::w32(out, d);
        const uint32_t m = M::r32(out + 4);
        if (m) {
            M::move(d, M::r32(b + 8), m << 1);
            ctx->gpr[3] = d;   // memcpy's answer
        }
        return;
    }
    M::w32(out, 0);
    M::w32(out + 4, 0);
    M::w32(out + 8, 0);
    ctx->gpr[3] = r3;
}
template void d3_InputGetBind<MemDirect>(ppu_context*);
template void d3_InputGetBind<MemOverlay>(ppu_context*);
