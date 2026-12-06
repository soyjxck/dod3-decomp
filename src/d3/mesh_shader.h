/* The shader a material draws a kind of mesh with (0016CDF4 and 00625794). Nothing is called and nothing is written. */
#pragma once
#include "cpu/decomp.h"

namespace mesh_shader {
enum : uint32_t {
    kShaderMap = 0x68,          /* of a material resource */
    kTables = 0x54,             /* of a shader map: a table's address for each vertex factory type */
    /* a table, a hashed set. Its elements are 16 bytes: shader type, shader, next element's number */
    kBuckets = 0x30,            /* the one bucket it has room for itself ... */
    kBucketsAt = 0x34,          /* ... or where the buckets are */
    kBucketCount = 0x38,
};

/* The shader, or 0: not there, or there as 0. The game then stops with a message: let the lifted body do that. */
template <class M> inline uint32_t find(uint32_t resource, uint32_t type, uint32_t vertex_factory)
{
    const uint32_t tables = M::r32(M::r32(resource + kShaderMap) + kTables);
    const uint32_t t = M::r32(tables + (M::r32(vertex_factory) << 2));
    if (!t) return 0;
    const uint32_t n = M::r32(t + kBucketCount);
    if (!n) return 0;
    const uint32_t at = M::r32(t + kBucketsAt);
    uint32_t i = M::r32((at ? at : t + kBuckets) + ((type & (n - 1)) << 2));
    if (i == 0xFFFFFFFFu) return 0;
    const uint32_t elements = M::r32(t);
    do {
        const uint32_t e = elements + (i << 4);
        if (M::r32(e) == type) return M::r32(e + 4);
        i = M::r32(e + 8);
    } while (i != 0xFFFFFFFFu);
    return 0;
}
}  // namespace mesh_shader
