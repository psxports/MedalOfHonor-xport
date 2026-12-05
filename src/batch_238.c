#include <string.h>
#include "batch.h"

void level2p_sub_80075438(uint32 owner, uint32 state)
{
    MATRIX matrix;
    VECTOR translation;
    uint32 source_x, source_y, source_z, flags, previous, offset, pool, index;
    uint32 first, second, x, y, extra, yaw, px, py, pz, tx, ty, tz;
    uint32 ax, ay, az, swap, distance, strength, action, result;

    FUNCTION_MARKER(0x80075438, "LEVEL2P.BIN");
    flags = r_u32(state);
    w_u32(state, flags | 0x8000);
    local_motion_native_outputs(owner, state, &source_x, &source_y, &source_z);
    flags = r_u32(state);
    previous = r_u32(state + 0x1F0);
    if (flags & 0x400)
    {
        memset(&translation, 0, sizeof(translation));
        offset = r_u32(0x80099100);
        pool = 0x80099104 + offset;
        for (index = 0; index < 8; index += 2)
        {
            first = xport_gte_read_control(index);
            second = xport_gte_read_control(index + 1);
            w_u32(pool + index * 4, first);
            w_u32(pool + (index + 1) * 4, second);
        }
        x = r_u32(owner + 0x20C);
        y = r_u32(state + 0x668);
        px = (sint32)(x - y) >> 16;
        x = r_u32(owner + 0x210);
        y = r_u32(state + 0x66C);
        extra = r_u32(owner + 0x2D4);
        py = (sint32)(x - y - extra + 0xFF6A0000) >> 16;
        x = r_u32(owner + 0x214);
        y = r_u32(state + 0x670);
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[2][2] = 0x1000;
        matrix.m[1][1] = 0x1000;
        matrix.m[0][0] = 0x1000;
        pz = (sint32)(x - y) >> 16;
        yaw = r_u32(owner + 0x22C);
        w_u32(0x80099100, offset + 32);
        yaw = 0 - yaw;
        RotMatrixY((sint32)yaw >> 16, &matrix);
        TransMatrix(&matrix, &translation);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        xport_gte_write_data(0, (px & 0xFFFF) | (py << 16));
        xport_gte_write_data(1, pz & 0xFFFF);
        xport_gte_execute(0x486012);
        tx = xport_gte_read_data(25);
        ty = xport_gte_read_data(26);
        tz = xport_gte_read_data(27);
        if ((sint32)ty > 0)
        {
            action = (sint32)tz > 0 ? 0x24 : 0x23;
            w_u32(state + 0x1F0, action);
        }
        else
        {
            action = (sint32)tz > 0 ? 0x26 : 0x25;
            w_u32(state + 0x1F0, action);
            level2p_sub_8006F44C(owner);
            ax = tx; ay = ty; az = tz;
            if ((sint32)ax < 0) ax = 0 - ax;
            if ((sint32)ay < 0) ay = 0 - ay;
            if ((sint32)az < 0) az = 0 - az;
            if ((sint32)ax < (sint32)ay) { swap = ax; ax = ay; ay = swap; }
            if ((sint32)ax < (sint32)az) { swap = ax; ax = az; az = swap; }
            distance = ax + ((sint32)(ay + az) >> 2);
            if ((sint32)distance >= 1000) distance = 1000;
            strength = 1000 - distance;
            w_u32(owner + 0x218, (strength * tx) << 3);
            w_u32(owner + 0x200, (strength * tz) << 3);
            w_u32(owner + 0x21C, (strength * ty) << 3);
            if (r_u32(state + 0x72C) & 0x100)
            {
                level2p_sub_800420C4(0, 0x2E, owner, 0x20000, 0,
                    0x8000, 0x1999, 0, 0, 0, 0);
                x = r_u32(owner + 0x21C);
                w_u32(owner + 0x21C, (sint32)x >> 2);
            }
            offset = r_u32(0x80099100) - 32;
            pool = 0x80099104 + offset;
            second = r_u32(pool + 4);
            w_u32(0x80099100, offset);
            first = r_u32(pool);
            xport_gte_write_control(0, first);
            xport_gte_write_control(1, second);
            for (index = 2; index < 8; index += 2)
            {
                second = r_u32(pool + (index + 1) * 4);
                first = r_u32(pool + index * 4);
                xport_gte_write_control(index, first);
                xport_gte_write_control(index + 1, second);
            }
        }
    }
    else
    {
        x = sub_8001552C() & 31;
        if (x < 10 || x == 30) action = 0x20;
        else if (x < 20 || x == 31) action = 0x21;
        else action = 0x22;
        w_u32(state + 0x1F0, action);
    }
    result = level2p_sub_80074F84(owner, state, previous, state + 0x100,
        source_z, source_x, source_y);
    level2p_sub_800751BC(owner, state, result, state + 0xA4, state + 0x100);
}
