#include <stdlib.h>
#include <string.h>
#include "batch.h"

uint32 direction_predicate_native(uint32 owner, XportMemoryRef first, XportMemoryRef second)
{
    uint32 axis_x, axis_y, axis_z, index;
    uint16 target, origin, delta[3];
    if ((first.kind != XPORT_MEMORY_REF_GUEST && first.kind != XPORT_MEMORY_REF_HOST) ||
        (second.kind != XPORT_MEMORY_REF_GUEST && second.kind != XPORT_MEMORY_REF_HOST))
        abort();
    if ((first.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(first.host_pointer, 6)) ||
        (second.kind == XPORT_MEMORY_REF_HOST && !xport_memory_readable(second.host_pointer, 6)))
        abort();
    axis_x = r_u16(owner + 0x344);
    axis_y = r_u16(owner + 0x34A);
    axis_z = r_u16(owner + 0x350);
    for (index = 0; index < 3; ++index) {
        if (second.kind == XPORT_MEMORY_REF_GUEST)
            target = r_u16(second.guest_address + index * 2);
        else
            memcpy(&target, (const uint8 *)second.host_pointer + index * 2, sizeof(target));
        if (first.kind == XPORT_MEMORY_REF_GUEST)
            origin = r_u16(first.guest_address + index * 2);
        else
            memcpy(&origin, (const uint8 *)first.host_pointer + index * 2, sizeof(origin));
        delta[index] = (uint16)(target - origin);
    }
    xport_gte_write_control(0, axis_x | (axis_y << 16));
    /* approved legacy repair: unproduced R21 is zero; later GTE observers remain unverified */
    xport_gte_write_control(1, axis_z);
    xport_gte_write_data(9, delta[0]);
    xport_gte_write_data(10, delta[1]);
    xport_gte_write_data(11, delta[2]);
    xport_gte_execute(0x41E012);
    return (sint32)xport_gte_read_data(25) > 0;
}

uint32 sub_8004C108(uint32 owner, uint32 first, uint32 second)
{
    /* original occurrences
     * LEVEL.BIN:0x8004C108
     * LEVEL2P.BIN:0x8004CB60
     */
    return direction_predicate_native(owner, xport_guest_ref(first), xport_guest_ref(second));
}
