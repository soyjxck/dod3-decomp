// D3FN 004DC200 FindSeqObjectsByClass ret=none unused=r3 depth=2
// USequence::FindSeqObjectsByClass(class, out array, recursive): every object of a Kismet sequence that is of the class
// is added to the array; then the same for the sequences inside it, one after the other, each with what is inside it.
//
// The script asks this of the whole tree (1,631 objects in 37 sequences, 101 classes, nothing found) about once a frame.
// The time went into waiting for memory, one object's class at a time. Here the tree is written down first, and then the
// objects that come next are fetched early while the present ones are looked at; and each class's line of parents is
// walked once, not for every object.
#include "d3/gcm.h"      // D3_LIFTED

D3_LIFTED_DECL(004DC200);

namespace {
enum : uint32_t {
    kObjects = 0xB0, kObjectsNum = 0xB4,     // USequence: its objects,
    kNested = 0xC8, kNestedNum = 0xCC,       //   and those of them that are sequences
    kClass = 0x34, kSuper = 0x40,            // UObject, UStruct
    kIsGame = 0x019BD6DC,                    // when 0, kNested is not used
    kMaxSequences = 512, kAhead = 32,
};

template <class M> inline void fetch(uint32_t ea)
{
    if constexpr (!M::overlay) __builtin_prefetch(vm_base + ea);
}

// The classes met lately, only to fetch them early
uint32_t s_met[256];
inline void met(uint32_t cls) { s_met[(cls >> 4 ^ cls >> 12) & 255] = cls; }
template <class M> inline void fetch_met()
{
    if constexpr (!M::overlay)
        for (uint32_t c : s_met) fetch<M>(c + kSuper);
}

// Is a class the wanted one, or made from it? The answers are kept for one call.
template <class M> struct ClassTest {
    uint32_t want;
    uint32_t key[256] = {};
    bool yes[256];
    explicit ClassTest(uint32_t w) : want(w) {}
    inline bool operator()(uint32_t cls)
    {
        const uint32_t k = (cls >> 4 ^ cls >> 11) & 255;
        if (__builtin_expect(key[k] != cls, 0)) {
            bool y = false;
            for (uint32_t c = cls; c && !(y = c == want);) {
                met(c);
                c = M::r32(c + kSuper);
            }
            key[k] = cls;
            yes[k] = y;
        }
        return yes[k];
    }
};

// 00010390: room for n elements of 4 bytes in an array that has room for fewer (max)
inline int32_t room_for(int32_t n, int32_t max)
{
    if (n <= 0) return 0;
    if (n <= 4 && max == 0) return 4;
    if (n <= 6 && max == 0) return 6;
    const int32_t t = (int32_t)((uint32_t)n * 3u);
    const int32_t r = (int32_t)((uint32_t)n + (uint32_t)((t >> 3) + (t < 0 && (t & 7) ? 1 : 0)) + 16u);
    return n <= r ? r : 0x7FFFFFFF;
}

template <class M> __attribute__((noinline)) void add(ppu_context* ctx, uint32_t sp, uint32_t out, uint32_t from)
{
    const uint32_t n = M::r32(out + 4), max = M::r32(out + 8);
    M::w32(out + 4, n + 1);
    if ((int32_t)(n + 1) > (int32_t)max) {
        const uint32_t room = (uint32_t)room_for((int32_t)(n + 1), (int32_t)max), data = M::r32(out);
        M::w32(out + 8, room);
        if (data | room) {
            ctx->gpr[1] = sp;
            ctx->gpr[3] = data;
            ctx->gpr[4] = room << 2;
            ctx->gpr[5] = 8;
            D3_CALL(M, ctx, 0001028C);
            M::w32(out, (uint32_t)ctx->gpr[3]);
        }
    }
    const uint32_t at = M::r32(out) + (n << 2);
    if (at) M::w32(at, M::r32(from));
}

struct Sequence {
    uint32_t objects;
    int32_t num;
    uint32_t sp;             // of the original's call for it
};
template <class M> struct Tree {
    uint32_t out, count = 0;
    bool recursive;
    Sequence seqs[kMaxSequences];
    // false: too many, or something that the original sees change under it
    bool gather(uint32_t seq, uint32_t sp)
    {
        if (count == kMaxSequences || out + 16 - seq < 0x200u) return false;
        const int32_t num = (int32_t)M::r32(seq + kObjectsNum);
        const uint32_t objects = num > 0 ? M::r32(seq + kObjects) : 0;
        seqs[count++] = { objects, num, sp };
        if (!recursive) return true;
        if (!M::r32(kIsGame)) return false;
        const int32_t inside = (int32_t)M::r32(seq + kNestedNum);
        if (inside <= 0) return true;
        const uint32_t list = M::r32(seq + kNested);
        if constexpr (!M::overlay) {
            for (int32_t i = 0; i < inside; i++) {
                const uint32_t s = M::r32(list + (uint32_t)i * 4);
                fetch<M>(s + kObjects);
                fetch<M>(s + kNestedNum);
            }
            for (int32_t i = 0; i < inside; i++)
                if (const uint32_t s = M::r32(list + (uint32_t)i * 4)) {
                    const uint32_t o = M::r32(s + kObjects);
                    fetch<M>(o);
                    fetch<M>(o + 64);
                    fetch<M>(M::r32(s + kNested));
                }
        }
        for (int32_t i = 0; i < inside; i++)
            if (const uint32_t s = M::r32(list + (uint32_t)i * 4))
                if (!gather(s, sp - 0x120)) return false;
        return true;
    }
};
}  // namespace

template <class M> void d3_FindSeqObjectsByClass(ppu_context* ctx)
{
    const uint64_t sp = ctx->gpr[1];
    const uint32_t out = (uint32_t)ctx->gpr[5], want = (uint32_t)ctx->gpr[4];
    Tree<M> t;
    t.out = out;
    t.recursive = (uint32_t)ctx->gpr[6] != 0;
    if (!t.gather((uint32_t)ctx->gpr[3], (uint32_t)sp - 0x120)) {
        D3_LIFTED(M, ctx, 004DC200);
        return;
    }
    ClassTest<M> test(want);
    if (t.count > 8) fetch_met<M>();
    uint32_t ahead_seq = 0;
    int32_t ahead_i = 0;
    auto ahead = [&]() {
        while (ahead_seq < t.count && ahead_i >= t.seqs[ahead_seq].num) {
            ahead_seq++;
            ahead_i = 0;
        }
        if (ahead_seq < t.count) fetch<M>(M::r32(t.seqs[ahead_seq].objects + (uint32_t)ahead_i++ * 4) + kClass);
    };
    if constexpr (!M::overlay)
        for (uint32_t i = 0; i < kAhead; i++) ahead();
    for (uint32_t s = 0; s < t.count; s++) {
        const Sequence q = t.seqs[s];
        for (int32_t i = 0; i < q.num; i++) {
            if constexpr (!M::overlay) ahead();
            const uint32_t at = q.objects + (uint32_t)i * 4, object = M::r32(at);
            if (!object) continue;
            if (want) {
                const uint32_t cls = M::r32(object + kClass);
                if (!cls || !test(cls)) continue;
            }
            add<M>(ctx, q.sp, out, at);
        }
    }
    ctx->gpr[1] = sp;
}

template void d3_FindSeqObjectsByClass<MemDirect>(ppu_context*);
template void d3_FindSeqObjectsByClass<MemOverlay>(ppu_context*);
