#include "batch.h"
#include "xport_trace.h"
#include <string.h>

uint32 relative_bearing_refs_native(uint32 owner, XportMemoryRef point, XportMemoryRef angle_output)
{
    SVECTOR orientation = {0}, direction = {0};
    sint32 origin, cross_y;
    uint32 bearing, heading, difference, chosen, magnitude;
    uint16 coordinate;
    uint32 angle;
    orientation.vx = r_u16(owner + 0x344); orientation.vz = r_u16(owner + 0x350);
    origin = r_s16(owner + 0x20E);
    if (point.kind == XPORT_MEMORY_REF_GUEST) coordinate = r_u16(point.guest_address);
    else memcpy(&coordinate, point.host_pointer, sizeof(coordinate));
    direction.vx = coordinate - origin;
    origin = r_s16(owner + 0x216);
    if (point.kind == XPORT_MEMORY_REF_GUEST) coordinate = r_u16(point.guest_address + 4);
    else memcpy(&coordinate, (const uint8 *)point.host_pointer + 4, sizeof(coordinate));
    direction.vz = coordinate - origin;
    bearing = ratan2(direction.vx, direction.vz);
    heading = r_u32(owner + 0x22C);
    while ((sint32)heading < -0x08000000) heading += 0x10000000;
    while ((sint32)heading > 0x08000000) heading -= 0x10000000;
    difference = (uint32)((sint32)heading >> 16) - bearing;
    chosen = 0x1000 - difference;
    if ((sint32)difference < (sint32)chosen) chosen = difference;
    angle = chosen << 16;
    if (angle_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(angle_output.guest_address, angle);
    else memcpy(angle_output.host_pointer, &angle, sizeof(angle));
    magnitude = (sint32)chosen < 0 ? 0 - chosen : chosen;
    xport_gte_write_control(0, orientation.vx); xport_gte_write_control(2, orientation.vy);
    xport_gte_write_control(4, orientation.vz);
    xport_gte_write_data(9, direction.vx); xport_gte_write_data(10, direction.vy);
    xport_gte_write_data(11, direction.vz); xport_gte_execute(0x178000C);
    xport_gte_read_data(9); cross_y = (sint16)xport_gte_read_data(10); xport_gte_read_data(11);
    if (magnitude - 0x641 < 0x2BB) return 3;
    if (magnitude - 0x259 >= 0x383) return 0;
    return cross_y < 0 ? 1 : 2;
}

uint32 sub_80056B00(uint32 owner, uint32 point, uint32 angle_output)
{
    FUNCTION_MARKER(0x80056B00, "LEVEL.BIN");
    return relative_bearing_refs_native(owner, xport_guest_ref(point), xport_guest_ref(angle_output));
}
