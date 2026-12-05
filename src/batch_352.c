#include "batch.h"

uint32 sub_8004B0F0(uint32 start, uint32 end, uint32 owner, uint32 best, uint32 point, uint32 normal, uint32 flags)
{
    FUNCTION_MARKER(0x8004B0F0, "LEVEL.BIN");
    return segment_planes_refs_native(xport_guest_ref(start), xport_guest_ref(end), owner,
        xport_guest_ref(best), xport_guest_ref(point), xport_guest_ref(normal), xport_guest_ref(flags), 0x8004B0F0);
}
