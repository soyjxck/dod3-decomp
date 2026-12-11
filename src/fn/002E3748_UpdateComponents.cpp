// D3FN 002E3748 UpdateComponents ret=none unused=r3,v2 depth=3
// AActor::UpdateComponentsInternal(this, collision only): attaches, attaches again or moves the components that need it.
// The actor's matrix is made when the first of them does (the original made it every time), and the components' empty
// UpdateChildComponents is not called.
// r3 stays unused=, not proven: the last component's slot 0x140 result or list address, only known inside d3/actor_components.h. Its callers are virtual; none is known to read it.
#include "d3/actor_components.h"
// D3ALSO 002CDA80 001924D4 002CDD68 00108D2C 005494C0

template <class M> void d3_UpdateComponents(ppu_context* ctx)
{
    d3ac::update_components<M>(ctx, (uint32_t)ctx->gpr[3], (uint32_t)ctx->gpr[4]);
}
template void d3_UpdateComponents<MemDirect>(ppu_context*);
template void d3_UpdateComponents<MemOverlay>(ppu_context*);
