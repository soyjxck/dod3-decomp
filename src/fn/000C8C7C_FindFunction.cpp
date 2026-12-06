// D3FN 000C8C7C FindFunction ret=r3 depth=1
// UObject::FindFunction(FName, UBOOL Global): the script function of that name, looked for in the object's script
// state and its parents (unless Global), then in its class and its parents. Each has a hash table of its functions.
#include "cpu/decomp.h"

namespace {
enum : uint32_t {
    kStateFrame = 0x14,     // UObject
    kClass = 0x34,
    kStateNode = 0x28,      // FStateFrame
    kSuper = 0x40,          // UState
    kElements = 0x80,       // its function table: 20-byte elements { FName 8, UFunction* 4, next in bucket 4, 4 }
    kInlineHash = 0xB0,
    kHash = 0xB4,
    kHashSize = 0xB8,
};

template <class M> inline uint32_t look(uint32_t state, uint64_t name)
{
    const uint32_t name_index = (uint32_t)(name >> 32);
    do {
        if (const uint32_t size = M::r32(state + kHashSize)) {
            const uint32_t h = M::r32(state + kHash);
            const uint32_t table = h ? h : state + kInlineHash;
            for (uint32_t e = M::r32(table + (name_index & (size - 1)) * 4); e != 0xFFFFFFFFu;) {
                const uint32_t el = M::r32(state + kElements) + e * 20;
                if (M::r64(el) == name) {
                    if (el)
                        if (const uint32_t f = M::r32(el + 8)) return f;
                    break;
                }
                e = M::r32(el + 12);
            }
        }
        state = M::r32(state + kSuper);
    } while (state);
    return 0;
}
}  // namespace

template <class M> void d3_FindFunction(ppu_context* ctx)
{
    const uint32_t self = (uint32_t)ctx->gpr[3];
    const uint64_t name = ctx->gpr[4];
    uint32_t f = 0;
    if (!(uint32_t)ctx->gpr[5])
        if (const uint32_t frame = M::r32(self + kStateFrame))
            if (const uint32_t state = M::r32(frame + kStateNode)) f = look<M>(state, name);
    if (!f)
        if (const uint32_t cls = M::r32(self + kClass)) f = look<M>(cls, name);
    ctx->gpr[3] = f;
}
template void d3_FindFunction<MemDirect>(ppu_context*);
template void d3_FindFunction<MemOverlay>(ppu_context*);
