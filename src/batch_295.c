#include "batch.h"

/* original: LEVEL.BIN 0x80072eec, 122 words */
void sub_80072EEC(uint32 particle)
{
    SVECTOR angles = { 0 };
    VECTOR translation = { 0 };
    MATRIX matrix = { 0 };
    PsxGteContext context;
    uint32 width, height, point, index, xy, z, x_result, y_result, z_result;

    FUNCTION_MARKER(0x80072EECu, "LEVEL.BIN");
    width = r_u8(particle + 0x70u);
    height = r_u8(particle + 0x71u);
    angles.vx = 0x400;
    angles.vy = (sint16)(sub_8001552C() >> 3);

    translation.vx = r_s16(particle + 0x36u);
    w_u16(particle + 0x6Cu, 0u);
    w_u16(particle + 0x64u, 0u);
    w_u16(particle + 0x5Cu, 0u);
    w_u16(particle + 0x54u, 0u);
    w_u16(particle + 0x60u, 0u - width);
    w_u16(particle + 0x50u, 0u - width);
    w_u16(particle + 0x5Au, 0u - height);
    w_u16(particle + 0x52u, 0u - height);
    w_u16(particle + 0x68u, width);
    w_u16(particle + 0x58u, width);
    w_u16(particle + 0x6Au, height);
    w_u16(particle + 0x62u, height);
    translation.vy = r_s16(particle + 0x3Au);
    translation.vz = r_s16(particle + 0x3Eu);

    /* the original rotation builder has no GTE effects */
    psx_gte_save_context(&context);
    RotMatrixYXZ(&angles, &matrix);
    psx_gte_restore_context(&context);
    TransMatrix(&matrix, &translation);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);

    for (index = 0u; index < 4u; ++index) {
        point = particle + 0x50u + index * 8u;
        xy = r_u32(point);
        z = r_u32(point + 4u);
        xport_gte_write_data(0u, xy);
        xport_gte_write_data(1u, z);
        xport_gte_execute(0x480012u);
        x_result = xport_gte_read_data(9u);
        y_result = xport_gte_read_data(10u);
        z_result = xport_gte_read_data(11u);
        w_u16(point, x_result);
        w_u16(point + 2u, y_result);
        w_u16(point + 4u, z_result);
    }
}
