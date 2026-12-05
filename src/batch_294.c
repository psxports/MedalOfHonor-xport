#include "batch.h"
#include <string.h>

void level_sub_80072310(uint32 effects, uint32 view)
{
    MATRIX matrix, *camera;
    VECTOR input, translated, scales;
    PsxGteContext context;
    uint32 buffer, orders, packet, end, index, record, value, angle, ty, tz;
    uint32 width, height, depth, red, green, blue, x0, y0, dx1, dx2, dy1, dy2;
    uint32 link, first, second, slot;
    sint32 x1, x2, y1, y2;
    FUNCTION_MARKER(0x80072310, "LEVEL.BIN");
    buffer = r_u32(view + 0x221C);
    orders = r_u32(view + 0x2218);
    packet = sub_80053BD4(buffer, &end);
    w_u16(0x1F800200, 0);
    w_u16(0x1F8001F8, 0);
    w_u16(0x1F8001F0, 0);
    w_u16(0x1F8001EE, 0);
    w_u16(0x1F8001EC, 0);
    w_u32(0x1F800210, 15);
    w_u32(0x1F800214, 15);
    end -= 40;
    if (end < packet + 200)
        return;
    for (index = 0; index < 5; ++index)
    {
        record = effects + index * 36;
        if (!(r_u32(record) & 1))
            continue;
        value = r_u32(record + 0x1C);
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = 0x1000;
        matrix.m[1][1] = 0x1000;
        matrix.m[2][2] = 0x1000;
        scales.vx = (sint32)value >> 4;
        scales.vy = scales.vx;
        scales.vz = 0;
        scales.pad = 0;
        angle = r_u32(record + 8);
        /* original scalar rotation leaves the shared GTE untouched */
        psx_gte_save_context(&context);
        RotMatrixZ((sint32)angle, &matrix);
        psx_gte_restore_context(&context);
        ScaleMatrix(&matrix, &scales);
        input.vx = r_s16(record + 0x12);
        input.vy = r_s16(record + 0x16);
        input.vz = r_s16(record + 0x1A);
        input.pad = 0;
        camera = (MATRIX *)psx_addr(0x8009C804, 32);
        if (!camera)
            xport_unimplemented_failfast();
        ApplyMatrixLV(camera, &input, &translated);
        matrix.t[0] = (sint32)((uint32)translated.vx + r_u32(0x8009C818));
        ty = r_u32(0x8009C81C);
        tz = r_u32(0x8009C820);
        matrix.t[1] = (sint32)((uint32)translated.vy + ty);
        matrix.t[2] = (sint32)((uint32)translated.vz + tz);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        width = r_u16(0x1F800210);
        height = r_u16(0x1F800214);
        w_u16(0x1F8001FE, height);
        w_u16(0x1F8001FC, width);
        w_u16(0x1F8001F4, width);
        w_u16(0x1F8001F6, 0 - height);
        xport_gte_write_data(0, r_u32(0x1F8001EC));
        xport_gte_write_data(1, r_u32(0x1F8001F0));
        xport_gte_write_data(2, r_u32(0x1F8001F4));
        xport_gte_write_data(3, r_u32(0x1F8001F8));
        xport_gte_write_data(4, r_u32(0x1F8001FC));
        xport_gte_write_data(5, r_u32(0x1F800200));
        xport_gte_execute(0x280030);
        if ((sint32)xport_gte_read_flag() < 0)
            continue;
        w_u32(0x1F800198, xport_gte_read_data(19));
        w_u32(0x1F8001BC, xport_gte_read_data(12));
        w_u32(0x1F8001C0, xport_gte_read_data(13));
        w_u32(0x1F8001C4, xport_gte_read_data(14));
        depth = r_u32(0x1F800198) - 800;
        w_u32(0x1F800198, depth);
        if ((sint32)depth < 0 || ((sint32)depth >> 4) >= 512)
            continue;
        red = r_u8(record + 0x20);
        green = r_u8(record + 0x21);
        blue = r_u8(record + 0x22);
        x1 = r_s16(0x1F8001C0);
        x0 = r_u16(0x1F8001BC);
        x2 = r_s16(0x1F8001C4);
        y1 = r_s16(0x1F8001C2);
        y0 = r_u16(0x1F8001BE);
        y2 = r_s16(0x1F8001C6);
        w_u8(packet + 3, 9);
        w_u8(packet + 7, 0x2E);
        w_u8(packet + 12, 0xC0);
        w_u8(packet + 28, 0xC0);
        w_u8(packet + 29, 31);
        w_u8(packet + 37, 31);
        w_u16(packet + 22, 0x2F);
        w_u8(packet + 13, 0);
        w_u8(packet + 20, 0xDF);
        w_u8(packet + 21, 0);
        w_u8(packet + 36, 0xDF);
        w_u16(packet + 14, 0x3EFF);
        dx1 = ((uint32)x1 - (uint32)(sint32)(sint16)x0) << 1;
        w_u8(packet + 4, red);
        w_u8(packet + 5, green);
        w_u8(packet + 6, blue);
        dy1 = (uint32)y1 - (uint32)(sint32)(sint16)y0;
        w_u16(packet + 8, r_u16(0x1F8001BC) + dx1);
        dx2 = ((uint32)x2 - (uint32)(sint32)(sint16)x0) << 1;
        w_u16(packet + 10, r_u16(0x1F8001BE) + dy1);
        w_u16(packet + 16, r_u16(0x1F8001BC) + dx2);
        dy2 = (uint32)y2 - (uint32)(sint32)(sint16)y0;
        w_u16(packet + 18, r_u16(0x1F8001BE) + dy2);
        w_u16(packet + 24, r_u16(0x1F8001BC) - dx2);
        w_u16(packet + 26, r_u16(0x1F8001BE) - dy2);
        w_u16(packet + 32, r_u16(0x1F8001BC) - dx1);
        w_u16(packet + 34, r_u16(0x1F8001BE) - dy1);
        link = packet & 0xFFFFFF;
        depth = r_u32(0x1F800198);
        first = r_u32(packet);
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        second = r_u32(slot);
        w_u32(packet, (first & 0xFF000000) | (second & 0xFFFFFF));
        depth = r_u32(0x1F800198);
        slot = orders + ((uint32)((sint32)depth >> 4) << 2);
        first = r_u32(slot);
        packet += 40;
        w_u32(slot, (first & 0xFF000000) | link);
    }
    sub_80053BF4(packet);
}
