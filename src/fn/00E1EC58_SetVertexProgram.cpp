// D3FN 00E1EC58 SetVertexProgram ret=none state=wip
// cellGcmSetVertexProgram's words (context, program header, ucode): the load slot (0x1E9C, twice the header's start
// slot), the instructions in blocks of eight (0xB80, 32 words each, then one block for the rest), the input mask
// (0x1FF0, the header's half at 4) and the register count limit (0x1EF8: 0x0020FFFF up to 32 registers, else
// 0x0030FFFF; the header's byte at 6). Not enough room before the buffer's end: the lifted body, callback and all.
// The instructions are moved as raw bytes (big-endian words stay as they are): a word-by-word copy with a byte swap
// each way measured slower than the lifted code on arm64 (1,395 against 1,140 ns a call).
#include "d3/gcm.h"
D3_LIFTED_DECL(00E1EC58);

template <class M> void d3_SetVertexProgram(ppu_context* ctx)
{
    const uint32_t c = (uint32_t)ctx->gpr[3], head = (uint32_t)ctx->gpr[4], code = (uint32_t)ctx->gpr[5];
    const uint32_t start = M::r16(head), n = M::r16(head + 2);
    const uint32_t blocks = n >> 3, rest = (n & 7) << 2;      // rest: words in the last block
    const uint32_t words = blocks * 33 + (rest ? rest + 1 : 0);
    uint32_t cur = M::r32(c + gcm::kCurrent);
    if ((uint32_t)(cur + words * 4 + 28) > M::r32(c + gcm::kEnd)) return D3_LIFTED(M, ctx, 00E1EC58);
    M::w32(cur, 0x00081E9C);
    M::w32(cur + 4, start);
    M::w32(cur + 8, start);
    cur += 12;
    uint32_t from = code;
    for (uint32_t b = 0; b < blocks; b++, from += 128, cur += 132) {
        M::w32(cur, 0x00800B80);
        M::move(cur + 4, from, 128);
    }
    if (rest) {
        M::w32(cur, rest << 18 | 0xB80);
        M::move(cur + 4, from, rest * 4);
        cur += 4 + rest * 4;
    }
    M::w32(cur, 0x00041FF0);
    M::w32(cur + 4, M::r16(head + 4));
    M::w32(cur + 8, 0x00041EF8);
    M::w32(cur + 12, M::r8(head + 6) > 0x20 ? 0x0030FFFFu : 0x0020FFFFu);
    M::w32(c + gcm::kCurrent, cur + 16);
}
template void d3_SetVertexProgram<MemDirect>(ppu_context*);
template void d3_SetVertexProgram<MemOverlay>(ppu_context*);
