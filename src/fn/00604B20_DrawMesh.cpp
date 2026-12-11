// D3FN 00604B20 DrawMesh ret=r3 depth=3
// One element of a mesh is drawn: (-, mesh, element). Nearly always an indexed draw from buffers (008B5C58). Meshes with
// vertices in memory of their own go to 008B4860 or 008B2228. A mesh with a decal has its scissor rectangle taken off.
#include "cpu/decomp.h"

template <class M> void d3_DrawMesh(ppu_context* ctx)
{
    const uint32_t mesh = (uint32_t)ctx->gpr[4];
    const uint32_t elements = M::r32(mesh + 0xB0), flags = M::r32(mesh + 0xD8);
    const uint32_t e = (elements ? elements : mesh) + (uint32_t)ctx->gpr[5] * 176;
    const uint32_t type = flags >> 24 & 7;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    if (!(flags >> 31)) {
        if (const uint32_t ib = M::r32(e + 0x80)) {
            const uint32_t least = M::r32(e + 0x90), most = M::r32(e + 0x94);
            ctx->gpr[3] = M::r32(ib + 0x14);
            ctx->gpr[4] = type;
            ctx->gpr[5] = 0;
            ctx->gpr[6] = least;
            ctx->gpr[7] = most - least + 1u;
            ctx->gpr[8] = M::r32(e + 0x84);
            ctx->gpr[9] = M::r32(e + 0x88);
            if (flags >> 12 & 1) ctx->gpr[1] = sp - 0x90 - 0x70;        // through 008B5F48, which only passes the call on
            D3_CALL(M, ctx, 008B5C58);
        } else {
            ctx->gpr[3] = type;
            ctx->gpr[4] = M::r32(e + 0x84);
            ctx->gpr[5] = M::r32(e + 0x88);
            D3_CALL(M, ctx, 008B5A3C);
        }
    } else {
        const uint32_t kind = flags >> 21 & 7;
        if (kind == 0 || kind == 5) {
            const uint32_t indices = M::r32(e + 0x9C);
            ctx->gpr[3] = type;
            if (indices) {
                const uint32_t least = M::r32(e + 0x90), most = M::r32(e + 0x94);
                ctx->gpr[4] = least;
                ctx->gpr[5] = most - least + 1u;
                ctx->gpr[6] = M::r32(e + 0x88);
                ctx->gpr[7] = indices;
                ctx->gpr[8] = M::r16(e + 0xA0);
                ctx->gpr[9] = M::r32(mesh + 0xE4);
                ctx->gpr[10] = M::r16(mesh + 0xE8);
                D3_CALL(M, ctx, 008B4860);
            } else if (!kind) {
                ctx->gpr[4] = M::r32(e + 0x88);
                ctx->gpr[5] = M::r32(mesh + 0xE4);
                ctx->gpr[6] = M::r16(mesh + 0xE8);
                D3_CALL(M, ctx, 008B2228);
            }
        } else if (kind == 1 || kind == 2) {
            ctx->gpr[3] = mesh;
            D3_CALL(M, ctx, 008B4C60);
        }
    }
    ctx->gpr[3] = M::r32(mesh + 0xD8) >> 16 & 1;   // r3 as the original leaves it unless 008B3080 runs: the decal bit
    if (M::r32(mesh + 0xD8) >> 16 & 1)
        if (const uint32_t decal = M::r32(mesh + 0xDC))
            if (!(M::r32(decal + 0x1A0) >> 22 & 1)) {
                ctx->gpr[1] = sp - 0x90;
                for (int i = 3; i < 8; i++) ctx->gpr[i] = 0;
                D3_CALL(M, ctx, 008B3080);
            }
    ctx->gpr[1] = sp;
}
template void d3_DrawMesh<MemDirect>(ppu_context*);
template void d3_DrawMesh<MemOverlay>(ppu_context*);
