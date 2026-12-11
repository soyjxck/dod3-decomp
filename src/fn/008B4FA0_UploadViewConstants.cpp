// D3FN 008B4FA0 UploadViewConstants ret=none unused=f1,r3,v2 depth=2
// (view) (25 callers): three vertex constant uploads through 00E1EFD4 on the GCM context at 01AC3E38 (read again for
// each): registers 0..3 from the matrix at 0x1D0, register 4 = { the point at 0x370 + the one at 0x250, the float at
// 0x37C }, register 5 = { the point at 0x250, 1 } (both built in the frame at 0x70 and 0x80); then the matrix copied to
// 01A2A630 (four aligned quadwords) and { the point at 0x250, 1 } to 01A2A670.
// D3ALSO 00E1EFD4
#include "d3/ppc_fp.h"

template <class M> void d3_UploadViewConstants(ppu_context* ctx)
{
    const uint32_t s = (uint32_t)ctx->gpr[3];
    const uint64_t entry = ctx->gpr[1];
    const uint32_t sp = (uint32_t)(entry - 0xB0);
    const float p0 = d3_rf<M>(s + 0x250), p1 = d3_rf<M>(s + 0x254), p2 = d3_rf<M>(s + 0x258);
    const float a0 = fp::Ppc::add(d3_rf<M>(s + 0x370), p0), a1 = fp::Ppc::add(d3_rf<M>(s + 0x374), p1);
    const float a2 = fp::Ppc::add(d3_rf<M>(s + 0x378), p2);
    M::w32(sp + 0x80, M::r32(s + 0x250));
    M::w32(sp + 0x84, M::r32(s + 0x254));
    M::w32(sp + 0x88, M::r32(s + 0x258));
    M::w32(sp + 0x7C, M::r32(s + 0x37C));
    M::w32(sp + 0x8C, 0x3F800000u);
    d3_wf<M>(sp + 0x70, a0);
    d3_wf<M>(sp + 0x74, a1);
    d3_wf<M>(sp + 0x78, a2);
    static const uint32_t kArgs[3][3] = { { 0, 4, 0 }, { 4, 1, 0x70 }, { 5, 1, 0x80 } };
    ctx->gpr[1] = sp;
    for (const auto& c : kArgs) {
        ctx->gpr[3] = M::r32(0x01AC3E38);
        ctx->gpr[4] = c[0];
        ctx->gpr[5] = c[1];
        ctx->gpr[6] = c[2] ? (uint64_t)sp + c[2] : (uint64_t)s + 0x1D0;
        D3_CALL(M, ctx, 00E1EFD4);
    }
    ctx->gpr[1] = entry;
    uint32_t q[16];
    for (uint32_t k = 0; k < 16; k++) q[k] = M::r32(((s + 0x1D0 + (k >> 2) * 16) & ~15u) + (k & 3) * 4);
    for (uint32_t k = 0; k < 16; k++) M::w32(0x01A2A630 + 4 * k, q[k]);
    M::w32(0x01A2A670, M::r32(s + 0x250));
    M::w32(0x01A2A674, M::r32(s + 0x254));
    M::w32(0x01A2A678, M::r32(s + 0x258));
    M::w32(0x01A2A67C, 0x3F800000u);
}
template void d3_UploadViewConstants<MemDirect>(ppu_context*);
template void d3_UploadViewConstants<MemOverlay>(ppu_context*);
