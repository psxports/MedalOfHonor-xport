#include "batch.h"
#include "xport_trace.h"
#include <string.h>

uint32 shape_line_refs_native(XportMemoryRef point, XportMemoryRef direction, uint32 squared_length,
    uint32 target, XportMemoryRef shape_output, uint32 shapes, uint32 count)
{
    uint32 position[3], delta[3], values[3], index, axis, found = 0;
    uint32 first, second, third, radius, metric, value;
    uint16 packed[3], bits;
    sint16 component;
    for (axis = 0; axis < 3; ++axis) {
        if (point.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(point.guest_address + 2 + axis * 4);
        else memcpy(&component, (const uint8 *)point.host_pointer + 2 + axis * 4, sizeof(component));
        position[axis] = (uint32)(sint32)component;
    }
    for (index = 0; (sint32)index < (sint32)count; ++index, shapes += 0x48) {
        value = r_u32(shapes + 8);
        if (value == 7) continue;
        for (axis = 0; axis < 3; ++axis) {
            value = r_u32(shapes + 0x20 + axis * 4);
            delta[axis] = value - position[axis];
            packed[axis] = (uint16)delta[axis];
        }
        for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, delta[axis]);
        xport_gte_execute(0xA00428);
        radius = r_u32(shapes + 0x38);
        first = xport_gte_read_data(25);
        second = xport_gte_read_data(26);
        third = xport_gte_read_data(27);
        metric = first + second + third - radius;
        if ((sint32)metric > 0) {
            xport_gte_write_control(0, packed[0] | ((uint32)packed[1] << 16));
            /* approved legacy repair: private R21 is zero, own dot consumes only MAC1 */
            xport_gte_write_control(1, packed[2]);
            for (axis = 0; axis < 3; ++axis) {
                if (direction.kind == XPORT_MEMORY_REF_GUEST) bits = r_u16(direction.guest_address + axis * 2);
                else memcpy(&bits, (const uint8 *)direction.host_pointer + axis * 2, sizeof(bits));
                values[axis] = bits;
            }
            for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, values[axis]);
            xport_gte_execute(0x41E012);
            value = xport_gte_read_data(25);
            if ((sint32)value <= 0 || (sint32)squared_length < (sint32)metric) continue;
            first = (uint32)(sint32)(sint16)packed[0];
            second = (uint32)(sint32)(sint16)packed[1];
            xport_gte_write_control(0, first);
            third = (uint32)(sint32)(sint16)packed[2];
            xport_gte_write_control(2, second);
            xport_gte_write_control(4, third);
            for (axis = 0; axis < 3; ++axis) {
                if (direction.kind == XPORT_MEMORY_REF_GUEST) component = r_s16(direction.guest_address + axis * 2);
                else memcpy(&component, (const uint8 *)direction.host_pointer + axis * 2, sizeof(component));
                values[axis] = (uint32)(sint32)component;
            }
            for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, values[axis]);
            xport_gte_execute(0x178000C);
            for (axis = 0; axis < 3; ++axis) values[axis] = xport_gte_read_data(9 + axis);
            for (axis = 0; axis < 3; ++axis) packed[axis] = (uint16)values[axis];
            for (axis = 0; axis < 3; ++axis) values[axis] = packed[axis];
            for (axis = 0; axis < 3; ++axis) xport_gte_write_data(9 + axis, values[axis]);
            xport_gte_execute(0xA00428);
            metric = r_u32(shapes + 0x38);
            first = xport_gte_read_data(25);
            second = xport_gte_read_data(26);
            third = xport_gte_read_data(27);
            value = first + second + third;
            if ((sint32)value > (sint32)metric) continue;
        }
        w_u32(shapes, 1);
        w_u32(target + 0x314, metric);
        if (!found) {
            found = 1;
            if (shape_output.kind == XPORT_MEMORY_REF_GUEST) w_u32(shape_output.guest_address, index);
            else memcpy(shape_output.host_pointer, &index, sizeof(index));
        }
    }
    return found;
}

static uint32 level_shape_query_native(XportMemoryRef point, XportMemoryRef direction,
    uint32 squared_length, uint32 target, XportMemoryRef shape_output)
{
    uint32 shapes, count;
    shapes = r_u32(target + 0x304);
    count = r_u16(target + 0x36);
    return shape_line_refs_native(point, direction, squared_length, target, shape_output, shapes, count);
}

uint32 sub_8004C76C(uint32 point, uint32 direction, uint32 squared_length, uint32 target, uint32 shape_output)
{
    FUNCTION_MARKER(0x8004C76C, "LEVEL.BIN");
    return level_shape_query_native(xport_guest_ref(point), xport_guest_ref(direction),
        squared_length, target, xport_guest_ref(shape_output));
}

uint32 level_shape_line_native_points(const uint32 *point, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output)
{
    return level_shape_query_native(xport_host_ref((void *)point), xport_host_ref((void *)direction),
        squared_length, target, xport_host_ref(shape_output));
}

uint32 level_shape_line_native(uint32 owner, const SVECTOR *direction, uint32 squared_length, uint32 target, uint32 *shape_output)
{
    return level_shape_query_native(xport_guest_ref(owner + 0x258), xport_host_ref((void *)direction),
        squared_length, target, xport_host_ref(shape_output));
}
