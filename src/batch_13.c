#include "batch.h"
#include <string.h>
#include <stdlib.h>

void sub_80044F10(uint32 owner, uint32 origin, uint32 output, uint32 explicit_point, uint32 model, uint32 first_point, uint32 second_point)
{
    FUNCTION_MARKER(0x80044F10, "LEVEL.BIN");
    (void)owner; (void)model;
    point_pair_aim_native(origin, output, xport_guest_ref(explicit_point), xport_guest_ref(first_point), xport_guest_ref(second_point));
}

void point_pair_aim_native(uint32 origin, uint32 output, XportMemoryRef explicit_point, XportMemoryRef first_point, XportMemoryRef second_point)
{
    uint32 start[3], end[3];
    sint16 component;
    if ((explicit_point.kind == XPORT_MEMORY_REF_GUEST && explicit_point.guest_address) ||
        (explicit_point.kind == XPORT_MEMORY_REF_HOST && explicit_point.host_pointer))
    {
        uint32 axis;
        if (explicit_point.kind == XPORT_MEMORY_REF_HOST &&
            !xport_memory_readable(explicit_point.host_pointer, 6u)) abort();
        for (axis = 0u; axis < 3u; ++axis) {
            if (explicit_point.kind == XPORT_MEMORY_REF_GUEST)
                component = r_s16(explicit_point.guest_address + axis * 2u);
            else memcpy(&component, (const uint8 *)explicit_point.host_pointer + axis * 2u, sizeof(component));
            end[axis] = (uint32)(sint32)component << 16;
        }
        aim_angles_refs_native(xport_guest_ref(origin), xport_host_ref(end), xport_guest_ref(output), 0);
        w_u32(output + 8, 0);
    }
    else
    {
        if (second_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(second_point.guest_address);
        else memcpy(&component, (const uint8 *)second_point.host_pointer, sizeof(component));
        end[0] = (uint32)(sint32)component << 16;
        if (second_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(second_point.guest_address + 2);
        else memcpy(&component, (const uint8 *)second_point.host_pointer + 2, sizeof(component));
        end[1] = (uint32)(sint32)component << 16;
        if (second_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(second_point.guest_address + 4);
        else memcpy(&component, (const uint8 *)second_point.host_pointer + 4, sizeof(component));
        end[2] = (uint32)(sint32)component << 16;
        if (first_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(first_point.guest_address);
        else memcpy(&component, (const uint8 *)first_point.host_pointer, sizeof(component));
        start[0] = (uint32)(sint32)component << 16;
        if (first_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(first_point.guest_address + 2);
        else memcpy(&component, (const uint8 *)first_point.host_pointer + 2, sizeof(component));
        start[1] = (uint32)(sint32)component << 16;
        if (first_point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(first_point.guest_address + 4);
        else memcpy(&component, (const uint8 *)first_point.host_pointer + 4, sizeof(component));
        start[2] = (uint32)(sint32)component << 16;
        aim_angles_refs_native(xport_host_ref(start), xport_host_ref(end), xport_guest_ref(output), 0);
    }
}
