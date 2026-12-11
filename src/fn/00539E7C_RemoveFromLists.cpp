// D3FN 00539E7C RemoveFromLists ret=r3 depth=3
// (-, object): takes the object out of every list it is in. The object holds those lists' addresses (TArray at 0x130:
// data, count, room); each list is a TArray of object addresses. An entry equal to the object gets the list's last
// entry in its place (RemoveSwap), and the list's room shrinks as TArray's does: (count / 4) * 4 + 4, or 0 when the
// list is empty and had no spare room; a change of room reallocates the data (appRealloc, alignment 8). Then the
// object's own array of lists is emptied and freed. r3 is 0 when that array had no room or no data, else what the
// freeing appRealloc left.
// D3ALSO 0001028C 00E9740C
#include "cpu/decomp.h"

template <class M> void d3_RemoveFromLists(ppu_context* ctx)
{
    const uint32_t obj = (uint32_t)ctx->gpr[4];
    const uint64_t entry = ctx->gpr[1], sp = entry - 0xB0;
    const auto realloc_ = [&](uint32_t data, uint32_t bytes) {
        ctx->gpr[1] = sp;
        ctx->gpr[3] = data;
        ctx->gpr[4] = bytes;
        ctx->gpr[5] = 8;
        D3_CALL(M, ctx, 0001028C);
        ctx->gpr[1] = entry;
        return (uint32_t)ctx->gpr[3];
    };
    for (int32_t i = 0; i < (int32_t)M::r32(obj + 0x134); i++) {
        const uint32_t list = M::r32(M::r32(obj + 0x130) + 4u * (uint32_t)i);
        int32_t count = (int32_t)M::r32(list + 4);
        if (count <= 0) continue;
        for (int32_t j = 0; j < count; j++) {
            const uint32_t data = M::r32(list);
            if (M::r32(data + 4u * (uint32_t)j) != obj) continue;
            if (count - j - 1 > 0) M::w32(data + 4u * (uint32_t)j, M::r32(data + 4u * (uint32_t)(count - 1)));
            const int32_t left = count - 1;
            const int32_t room = (int32_t)M::r32(list + 8);
            M::w32(list + 4, (uint32_t)left);
            int32_t want = 0;
            if (room > left || left > 0) want = left / 4 * 4 + 4;
            count = left;
            if (want != room) {
                const uint32_t d = M::r32(list);
                M::w32(list + 8, (uint32_t)want);
                if (d | (uint32_t)want) {
                    M::w32(list, realloc_(d, (uint32_t)want << 2));
                    count = (int32_t)M::r32(list + 4);
                }
            }
            j--;            // the entry moved in is looked at next
        }
    }
    const uint32_t room = M::r32(obj + 0x138);
    M::w32(obj + 0x134, 0);
    ctx->gpr[3] = 0;
    if (!room) return;
    const uint32_t data = M::r32(obj + 0x130);
    M::w32(obj + 0x138, 0);
    if (!data) return;
    M::w32(obj + 0x130, realloc_(data, 0));
}
template void d3_RemoveFromLists<MemDirect>(ppu_context*);
template void d3_RemoveFromLists<MemOverlay>(ppu_context*);
