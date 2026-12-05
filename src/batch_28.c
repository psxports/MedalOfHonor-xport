#include "batch.h"
#include "psx.h"
#include <string.h>

void sub_8004ADC8(uint32 owner, uint32 input, uint32 output)
{
    SVECTOR angles = { 0 };
    MATRIX rotation;
    PsxGteContext context;
    uint32 value, x, y, z;
    FUNCTION_MARKER(0x8004ADC8, "LEVEL.BIN");
    angles.vx = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x22A));
    angles.vy = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x22E));
    angles.vz = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x232));
    memset(&rotation, 0, sizeof(rotation));
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &rotation);
    psx_gte_restore_context(&context);
    SetRotMatrix(&rotation);
    value = r_u32(input); xport_gte_write_data(0, value);
    value = r_u32(input + 4); xport_gte_write_data(1, value);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
    w_u16(output, x); w_u16(output + 2, y); w_u16(output + 4, z);
}

void sub_8004AEA0(uint32 owner, uint32 first, uint32 first_output, uint32 second, uint32 second_output, uint32 third, uint32 third_output)
{
    SVECTOR angles = { 0 };
    MATRIX rotation;
    PsxGteContext context;
    uint32 inputs[3], outputs[3], index, position, value, x, y, z;
    FUNCTION_MARKER(0x8004AEA0, "LEVEL.BIN");
    inputs[0] = first; inputs[1] = second; inputs[2] = third;
    outputs[0] = first_output; outputs[1] = second_output; outputs[2] = third_output;
    angles.vx = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x22A));
    angles.vy = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x22E));
    angles.vz = (sint16)(0u - (uint32)(sint32)r_s16(owner + 0x232));
    memset(&rotation, 0, sizeof(rotation));
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &rotation);
    psx_gte_restore_context(&context);
    SetRotMatrix(&rotation);
    for (index = 0; index < 3; ++index)
    {
        position = (uint32)(sint32)r_s16(owner + 0x20E); value = r_u16(inputs[index]); x = value - position;
        position = (uint32)(sint32)r_s16(owner + 0x212); value = r_u16(inputs[index] + 2); y = value - position;
        position = (uint32)(sint32)r_s16(owner + 0x216); value = r_u16(inputs[index] + 4); z = value - position;
        xport_gte_write_data(0, (x & 0xFFFF) | (y << 16));
        xport_gte_write_data(1, (uint32)(sint32)(sint16)z);
        xport_gte_execute(0x486012);
        x = xport_gte_read_data(25); y = xport_gte_read_data(26); z = xport_gte_read_data(27);
        w_u16(outputs[index], x); w_u16(outputs[index] + 2, y); w_u16(outputs[index] + 4, z);
    }
}
