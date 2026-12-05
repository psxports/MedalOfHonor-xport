#include "batch.h"
#include "xport_trace.h"
#include <string.h>

uint32 sub_80045808(uint32 owner, uint32 identity, uint32 first_bone, uint32 second_bone, uint32 lifetime, uint32 speed, uint32 point, uint32 parameter8, uint32 parameter9)
{
    MATRIX matrix;
    VECTOR transformed = { 0 };
    uint32 object, data, flags, role, random, result;
    sint32 input_z, angle;
    FUNCTION_MARKER(0x80045808u, "LEVEL.BIN");
    object = level_sub_8004532C(owner, 0x13F3u, identity, speed << 16, first_bone, second_bone,
        point, 0x20u, 0xA0000u, 150u, 0u, 0u, parameter8, parameter9, 0u, 0u, 0u, 0u);
    if (!object) return 0u;
    w_u16(object + 0x2ECu, 40u);
    w_u32(object + 0x2D4u, 0x280000u);
    w_u32(object + 0x37Cu, 0x80043AD4u);
    w_u32(object + 0x374u, 0x80044014u);
    flags = r_u32(object + 0xCu);
    role = r_u32(object + 0x10u);
    data = r_u32(object + 0x388u);
    w_u32(object + 0xCu, flags | 0x40000A0u);
    w_u32(object + 0x10u, role | 0x40u);
    w_u16(data + 0x38u, 0x4349u);
    w_u8(data + 0x41u, lifetime);
    w_u32(data + 0x34u, 0x30000u);
    random = sub_8001552C();
    w_u32(data + 0x68u, ((random << 12) >> 15) << 16);
    w_u32(data + 0x6Cu, 0u);
    w_u32(data + 0x70u, 0u);
    random = sub_8001552C();
    w_u32(data + 0x74u, ((random * 650u >> 15) + 200u) << 16);
    random = sub_8001552C();
    w_u32(data + 0x78u, ((random * 30u >> 15) + 10u) << 16);
    w_u32(data + 0x7Cu, 0u);
    w_u8(data + 0x42u, 120u);
    w_u32(object + 0x230u, 0u);
    input_z = r_s16(object + 0x202u);
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = 0x1000;
    matrix.m[1][1] = 0x1000;
    matrix.m[2][2] = 0x1000;
    angle = r_s16(object + 0x22Au);
    RotMatrixX(angle, &matrix);
    TransMatrix(&matrix, &transformed);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    xport_gte_write_data(0u, 0u);
    /* vz0 discards the original vector padding halfword */
    xport_gte_write_data(1u, input_z);
    xport_gte_execute(0x486012u);
    transformed.vx = xport_gte_read_data(25u);
    transformed.vy = xport_gte_read_data(26u);
    transformed.vz = xport_gte_read_data(27u);
    w_u32(object + 0x21Cu, (uint32)transformed.vy << 16);
    result = transformed.vz;
    w_u32(object + 0x228u, 0u);
    w_u16(object + 0x2E8u, 76u);
    w_u32(object + 0x200u, result << 16);
    return object;
}
