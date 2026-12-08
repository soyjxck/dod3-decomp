/*
 * Cast<T>(object) as the game inlines it: the object when its class (0x34) or one of the class's supers (0x40) is the
 * class `cls`, else 0. The class pointer itself comes from a lazily filled global the caller handles (StaticClass);
 * when that is still 0 the object is returned as it is, as in the original.
 */
#pragma once
#include "cpu/decomp.h"

namespace d3cast {
template <class M> inline uint32_t to(uint32_t obj, uint32_t cls)
{
    if (!cls) return obj;
    for (uint32_t c = M::r32(obj + 0x34); c; c = M::r32(c + 0x40))
        if (c == cls) return obj;
    return 0;
}
}  // namespace d3cast
