#include <string.h>
#include "batch.h"

static void level_instance_sphere_bounds_refs_native(uint32 owner, XportMemoryRef lower, XportMemoryRef upper)
{
    sint32 component, first, largest;
    sint16 width[3], halfword;
    uint32 axis, base;

    for (axis = 0; axis < 3; ++axis) {
        if (upper.kind == XPORT_MEMORY_REF_GUEST)
            component = r_s16(upper.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)upper.host_pointer + axis * 2, sizeof(halfword));
            component = halfword;
        }
        if (lower.kind == XPORT_MEMORY_REF_GUEST)
            first = r_s16(lower.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)lower.host_pointer + axis * 2, sizeof(halfword));
            first = halfword;
        }
        component -= first;
        if (component < 0) component = -component;
        width[axis] = (sint16)component;
    }
    largest = width[0] < width[1] ? width[1] : width[0];
    if (largest < width[2]) largest = width[2];
    w_u16(owner + 0x2E8, (largest + 30) >> 1);
    for (axis = 0; axis < 3; ++axis) {
        if (lower.kind == XPORT_MEMORY_REF_GUEST)
            base = r_u16(lower.guest_address + axis * 2);
        else {
            memcpy(&halfword, (const uint8 *)lower.host_pointer + axis * 2, sizeof(halfword));
            base = (uint16)halfword;
        }
        w_u16(owner + 0x2D8 + axis * 2, base + (uint32)(width[axis] >> 1));
    }
}

void level_instance_sphere_bounds_native(uint32 owner, const sint16 lower[4], const sint16 upper[4])
{
    level_instance_sphere_bounds_refs_native(owner, xport_host_ref((void *)lower), xport_host_ref((void *)upper));
}

void sub_8005D238(uint32 owner, uint32 first_point, uint32 second_point)
{
    FUNCTION_MARKER(0x8005D238, "LEVEL.BIN");
    level_instance_sphere_bounds_refs_native(owner, xport_guest_ref(first_point), xport_guest_ref(second_point));
}
