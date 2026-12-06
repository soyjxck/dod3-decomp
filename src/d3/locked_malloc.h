// GMalloc, the allocator with a lock around it: the object at 0x0197FFA0 takes its lock (+0x10), calls the same slot of
// the allocator behind it (+0x04) and gives the lock back. The lock's calls are the original ones, in the same order;
// what is between them is called directly when it is the allocator of heap.h.
//
// r1 as the caller of the slot has it. These leave r3 as the result and change no other register a caller reads.
#pragma once
#include "d3/heap.h"

namespace d3mem {

enum : uint32_t {
    kGMalloc = 0x0197FFA0, kMallocCode = 0x0141ADA0, kReallocCode = 0x0141AE28, kFreeCode = 0x0141AEC0,
    kPlainMalloc = 0x008CD6A0, kPlainRealloc = 0x008CDC20, kPlainFree = 0x008CDA38
};

template <class M> inline uint32_t slot(uint32_t object, uint32_t at) { return M::r32(M::r32(M::r32(object) + at)); }

template <class M> inline void lock(ppu_context* ctx, uint32_t self)
{
    ctx->gpr[3] = self + 16;
    ctx->gpr[4] = 0;
    D3_CALL(M, ctx, 0157F0A0);          // sys_lwmutex_lock(the lock, no time limit)
}
template <class M> inline void unlock(ppu_context* ctx, uint32_t self)
{
    ctx->gpr[3] = self + 16;
    D3_CALL(M, ctx, 0157F0D8);          // sys_lwmutex_unlock
}

// The allocator behind: its Malloc, Free and Realloc, r1 as its callers have it.
template <class M> inline uint32_t plain_malloc(ppu_context* ctx, uint32_t obj, uint32_t size, uint32_t align)
{
    const uint32_t code = slot<M>(obj, 8);
    if (code == kPlainMalloc) return heap::malloc_any<M>(ctx, obj, size, align);
    ctx->gpr[3] = obj;
    ctx->gpr[4] = size;
    ctx->gpr[5] = align;
    d3_icall<M>(ctx, code);
    return (uint32_t)ctx->gpr[3];
}
template <class M> inline void plain_free(ppu_context* ctx, uint32_t obj, uint32_t mem)
{
    const uint32_t code = slot<M>(obj, 0x10);
    if (code == kPlainFree && heap::free_any<M>(ctx, mem)) return;
    ctx->gpr[3] = obj;
    ctx->gpr[4] = mem;
    d3_icall<M>(ctx, code);
}
template <class M> inline uint32_t plain_realloc(ppu_context* ctx, uint32_t obj, uint32_t mem, uint32_t size, uint32_t align)
{
    const uint32_t code = slot<M>(obj, 0xC);
    const uint32_t empty = code == kPlainRealloc ? M::r32(heap::kEmpty) : 0;    // what stands for a block of no bytes
    if (code != kPlainRealloc || (!mem && !size && !empty)) {
        ctx->gpr[3] = obj;
        ctx->gpr[4] = mem;
        ctx->gpr[5] = size;
        ctx->gpr[6] = align;
        d3_icall<M>(ctx, code);
        return (uint32_t)ctx->gpr[3];
    }
    if (!mem && !size) return empty;
    if (mem == empty) {
        if (!size) return 0;
        mem = 0;
    }
    const uint64_t sp = ctx->gpr[1];
    uint32_t now = 0;
    if (size) {
        const uint32_t c = slot<M>(obj, 8);
        if (c == kPlainMalloc) now = heap::malloc_any<M>(ctx, obj, size, align);
        else {
            ctx->gpr[1] = sp - 0xA0;
            now = plain_malloc<M>(ctx, obj, size, align);
            ctx->gpr[1] = sp;
        }
    }
    if (!mem) return now;
    if (size) {
        const uint32_t had = heap::usable<M>(mem), n = size < had ? size : had;
        if (n) M::move(now, mem, n);
    }
    const uint32_t c = slot<M>(obj, 0x10);
    if (c != kPlainFree || !heap::free_any<M>(ctx, mem)) {
        ctx->gpr[1] = sp - 0xA0;
        ctx->gpr[3] = obj;
        ctx->gpr[4] = mem;
        d3_icall<M>(ctx, c);
        ctx->gpr[1] = sp;
    }
    return now;
}

// The three slots, with the lock.
template <class M> inline void locked_malloc(ppu_context* ctx, uint32_t self, uint32_t size, uint32_t align)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    lock<M>(ctx, self);
    const uint32_t p = plain_malloc<M>(ctx, M::r32(self + 4), size, align);
    unlock<M>(ctx, self);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
}
template <class M> inline void locked_realloc(ppu_context* ctx, uint32_t self, uint32_t mem, uint32_t size, uint32_t align)
{
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0xA0;
    lock<M>(ctx, self);
    const uint32_t p = plain_realloc<M>(ctx, M::r32(self + 4), mem, size, align);
    unlock<M>(ctx, self);
    ctx->gpr[1] = sp;
    ctx->gpr[3] = p;
}
template <class M> inline void locked_free(ppu_context* ctx, uint32_t self, uint32_t mem)
{
    if (!mem) return;
    const uint64_t sp = ctx->gpr[1];
    ctx->gpr[1] = sp - 0x90;
    lock<M>(ctx, self);
    plain_free<M>(ctx, M::r32(self + 4), mem);
    unlock<M>(ctx, self);
    ctx->gpr[1] = sp;
}
}  // namespace d3mem
