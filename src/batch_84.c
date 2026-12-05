#include <string.h>
#include "batch.h"

void sub_80060FC4(uint32 object, uint32 source)
{
    SVECTOR rotation, vector;
    MATRIX matrix;
    PsxGteContext context;
    uint32 state, first, second, x, z, absolute_x, absolute_z;
    sint32 angle;
    FUNCTION_MARKER(0x80060FC4, "LEVEL.BIN");
    angle = r_s16(object + 0x22A);
    state = r_u32(object + 0x388);
    rotation.vx = -angle;
    rotation.vy = -r_s16(state + 0x186);
    rotation.vz = -r_s16(object + 0x232);
    rotation.pad = 0;
    memset(&matrix, 0, sizeof(matrix));
    /* original scalar SDK leaves GTE untouched */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&rotation, &matrix);
    psx_gte_restore_context(&context);
    SetRotMatrix(&matrix);
    first = r_u32(source + 0x258);
    second = r_u32(source + 0x20C);
    vector.vx = (sint16)((first - second) >> 16);
    first = r_u32(source + 0x25C);
    second = r_u32(source + 0x210);
    vector.vy = (sint16)((first - second) >> 16);
    first = r_u32(source + 0x260);
    second = r_u32(source + 0x214);
    vector.vz = (sint16)((first - second) >> 16);
    xport_gte_write_data(0, (uint16)vector.vx | ((uint32)(uint16)vector.vy << 16));
    xport_gte_write_data(1, (uint16)vector.vz);
    xport_gte_execute(0x486012);
    x = xport_gte_read_data(25);
    (void)xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    absolute_x = (sint32)x < 0 ? 0 - x : x;
    absolute_z = (sint32)z < 0 ? 0 - z : z;
    if ((sint32)absolute_z < (sint32)absolute_x)
    {
        if ((sint32)x < 0) w_u32(0x8009A594, 40);
        if ((sint32)x > 0) w_u32(0x8009A590, 40);
    }
    else
    {
        if ((sint32)z < 0) w_u32(0x8009A59C, 40);
        if ((sint32)z > 0) w_u32(0x8009A598, 40);
    }
}
