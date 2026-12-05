#include "batch.h"
#include "psx.h"

void sub_8008FDF8(uint32 owner)
{
    uint32 state, normal[2], words[3], matrix, x, y, z, value, other;
    uint32 group, particle, mode, index, lifetime, camera, camera_state, light, random, bits;
    uint32 angle, cosine, sine;
    sint32 floor, radius, base, spread, square_radius;
    FUNCTION_MARKER(0x8008FDF8, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    floor = (sint16)level_ground_owner_native(owner, normal);
    if (floor != -32767 && r_s16(owner + 0x212) - floor + 550 >= 0) {
        value = r_u32(owner + 0x38);
        w_u32(owner + 0x38, value | 2);
    }
    matrix = owner + 0x340;
    words[0] = r_u32(matrix);
    words[1] = r_u32(matrix + 4);
    xport_gte_write_control(0, words[0]);
    xport_gte_write_control(1, words[1]);
    words[0] = r_u32(matrix + 8);
    words[1] = r_u32(matrix + 12);
    words[2] = r_u32(matrix + 16);
    xport_gte_write_control(2, words[0]);
    xport_gte_write_control(3, words[1]);
    xport_gte_write_control(4, words[2]);
    words[0] = r_u32(matrix + 20);
    words[1] = r_u32(matrix + 24);
    xport_gte_write_control(5, words[0]);
    words[2] = r_u32(matrix + 28);
    xport_gte_write_control(6, words[1]);
    xport_gte_write_control(7, words[2]);
    xport_gte_write_data(0, r_u32(state + 0x2C));
    xport_gte_write_data(1, r_u32(state + 0x30));
    xport_gte_execute(0x480012);
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    w_u16(state + 0x34, x);
    w_u16(state + 0x36, y);
    w_u16(state + 0x38, z);
    level_sub_8003FBFC(owner);
    level_sub_8003F8F0(owner);
    if (r_u32(owner + 0x54)) {
        angle = r_u32(owner + 0x64) << 8;
        if (angle == 0x1000) {
            w_u32(owner + 0x64, 0);
            angle = 0;
        }
        cosine = rcos((sint32)angle);
        sine = rsin((sint32)angle);
        w_u32(owner + 0x21C, 0xFED40000);
        value = r_u32(owner + 0x68);
        w_u32(owner + 0x228, value + (cosine << 10));
        value = r_u32(owner + 0x6C);
        value += sine << 10;
        other = r_u32(owner + 0x22C);
        w_u32(owner + 0x230, value);
        value = r_u32(owner + 0x64);
        w_u32(owner + 0x22C, other + 0xC80000);
        w_u32(owner + 0x64, value + 1);
    }
    group = state + 0x9C4;
    mode = r_u32(owner + 0x58);
    if (mode == 1) {
        w_u16(state + 8, 2);
        w_u16(state + 0xC, 210);
        w_u16(state + 0xE, 64);
        w_u16(state + 2, 0);
        w_u16(state + 6, 90);
        w_u16(state + 0xA, 90);
        w_u8(group + 1, 30);
        w_u8(group, 1);
        w_u32(group + 8, 0xF0000);
        w_u32(group + 4, 0x27FFF);
        w_u32(group + 0xC, 0xFFFFE000);
        particle = state + 0x9E4;
        for (index = 0; index < 40; ++index, particle += 60)
            sub_8008F5B0(group, particle, owner);
        w_u32(owner + 0x58, 0);
    } else if (mode == 2) {
        w_u16(state + 6, 10);
        w_u16(state + 0xA, 10);
        w_u16(state + 0xE, 32);
        w_u16(state + 2, 0);
        w_u16(state + 8, 30);
        w_u16(state + 0xC, 0);
        w_u8(group + 1, 30);
        w_u8(group, 1);
        w_u32(group + 8, 0xF0000);
        w_u32(group + 4, 0x27FFF);
        w_u32(group + 0xC, 0xFFFFE000);
        w_u32(owner + 0x58, 0);
    }
    if (r_u8(group) == 2) w_u16(state + 2, 1);
    else sub_8008FA60(owner, group);
    group = state + 0x44;
    mode = r_u32(owner + 0x60);
    if (mode == 1) {
        w_u16(state + 0x18, 250);
        w_u16(state + 0x1C, 6);
        w_u16(state, 0);
        w_u16(state + 0x12, 0);
        w_u16(state + 0x14, 0);
        w_u16(state + 0x16, 0);
        w_u16(state + 0x1A, 40);
        w_u8(group + 1, 40);
        w_u16(state + 0x1E, 40);
        w_u8(group, 1);
        w_u32(group + 4, 0x8000);
        w_u32(group + 8, 0xF0000);
        w_u32(group + 0xC, 0xFFFFFE00);
        particle = state + 0x64;
        lifetime = 0;
        for (index = 0; index < 40; ++index, particle += 60) {
            sub_8008F7E4(group, particle, owner, lifetime);
            random = sub_8001552C();
            lifetime += (random * 2) >> 15;
        }
        camera = r_u32(0x8009D638);
        w_u32(owner + 0x60, 0);
        sub_80046C50(camera, 125, 30);
        sub_8004D8DC(0, 0, 250, 30, 1);
    } else if (mode == 2) {
        w_u16(state + 0x18, 450);
        w_u16(state + 0x1A, 80);
        w_u16(state + 0x1C, 5);
        w_u16(state, 0);
        w_u16(state + 0x12, 0);
        w_u16(state + 0x14, 0);
        w_u16(state + 0x16, 0);
        w_u8(group + 1, 40);
        w_u16(state + 0x1E, 40);
        w_u8(group, 1);
        w_u32(group + 8, 0xF0000);
        w_u32(group + 4, 0x1818E);
        w_u32(group + 0xC, 0xFFFFFE00);
        particle = state + 0x64;
        lifetime = 0;
        for (index = 0; index < 40; ++index, particle += 60) {
            sub_8008F7E4(group, particle, owner, lifetime);
            random = sub_8001552C();
            lifetime += (random * 2) >> 15;
        }
        camera = r_u32(0x8009D638);
        w_u32(owner + 0x60, 0);
        sub_80046C50(camera, 8, 10);
        sub_8004D8DC(0, 0, 220, 30, 1);
    }
    if (r_u8(group) == 2) w_u16(state, 1);
    else sub_8008FA60(owner, group);
    mode = r_u32(owner + 0x5C);
    if (mode == 1 || mode == 2) {
        w_u16(state + 0x26, 100);
        value = mode == 1 ? 250 : 750;
        w_u16(state + 0x28, value);
        w_u16(state + 0x24, value);
        w_u16(state + 0x20, 1);
        w_u16(state + 0x22, mode == 1 ? 25 : 50);
        w_u32(owner + 0x5C, 0);
    }
    light = r_u32(0x800AB8D8);
    if (light) {
        value = r_u16(state + 0x34);
        w_u32(light + 0x20C, value << 16);
        value = r_u16(state + 0x36);
        w_u32(light + 0x210, value << 16);
        value = r_u16(state + 0x38);
        w_u32(light + 0x214, value << 16);
        if (!r_s16(state)) {
            random = sub_8001552C();
            value = (random * 20) >> 15;
            w_u8(0x800AA188, value + 70);
            w_u8(0x800AA189, value + 30);
            w_u8(0x800AA18A, value);
            random = sub_8001552C();
            value = r_u16(state + 0x18);
            bits = value * 4 - 50 + ((random * 100) >> 15);
            square_radius = (sint16)bits;
            w_u16(0x800AA18C, bits);
            light = r_u32(0x800AB8D8);
            w_u32(0x800AA160, 0);
            w_u32(0x800AA190, square_radius * square_radius);
            radius = r_s16(state + 0x18);
            w_u32(0x8009D650, light);
            if (radius > 400) {
                camera = r_u32(0x8009D638);
                camera_state = r_u32(camera + 0x388);
                if (!r_s16(camera_state + 0xCC)) {
                    w_u16(camera_state + 0xCC, 8);
                    w_u16(camera_state + 0xCE, 10);
                    sub_8004D8DC(0, 0, 220, 30, 1);
                }
                radius = r_s16(state + 0x18);
                if (radius > 400) {
                    camera = r_u32(0x8009D638);
                    camera_state = r_u32(camera + 0x388);
                    if (!r_s16(camera_state + 0xCC)) {
                        w_u16(camera_state + 0xCC, 8);
                        w_u16(camera_state + 0xCE, 10);
                        sub_8004D8DC(0, 0, 220, 30, 1);
                    }
                }
            }
        } else {
            if (!r_s16(state + 0x20)) return;
            random = sub_8001552C();
            value = (random * 20) >> 15;
            w_u8(0x800AA188, value + 70);
            w_u8(0x800AA189, value + 30);
            w_u8(0x800AA18A, value);
            random = sub_8001552C();
            bits = ((random * 50) >> 15) + 475;
            square_radius = (sint16)bits;
            w_u16(0x800AA18C, bits);
            light = r_u32(0x800AB8D8);
            w_u32(0x800AA160, 0);
            w_u32(0x8009D650, light);
            w_u32(0x800AA190, square_radius * square_radius);
        }
    }
    if (r_s16(state + 0x20)) {
        radius = r_s16(state + 0x22);
        base = r_s16(state + 0x24);
        spread = -radius;
        if (radius) {
            random = sub_8001552C();
            radius = r_s16(state + 0x22);
            spread = (((sint32)random * (radius * 2)) >> 15) - radius;
        }
        w_u16(state + 0x28, base + spread);
    }
}

void sub_80090938(uint32 owner)
{
    uint32 target[3], origin[3], x, z, difference;
    uint32 angle_x, angle_z, flags;
    sint32 coordinate;
    FUNCTION_MARKER(0x80090938, "LEVEL.BIN");
    coordinate = r_s16(owner + 0x3A4);
    w_u32(owner + 0x54, 1);
    target[0] = (uint32)coordinate << 16;
    target[1] = (uint32)r_s16(owner + 0x3A6) << 16;
    target[2] = (uint32)r_s16(owner + 0x3A8) << 16;
    x = r_u32(owner + 0x20C);
    difference = x - target[0];
    z = r_u32(owner + 0x214);
    origin[0] = target[0] - difference;
    difference = z - target[2];
    origin[2] = target[2] - difference;
    coordinate = r_s16(owner + 0x3A6);
    origin[1] = ((uint32)coordinate - 15000) << 16;
    aim_angles_refs_native(xport_host_ref(origin), xport_host_ref(target), xport_guest_ref(owner + 0x228), 0);
    angle_x = r_u32(owner + 0x228);
    angle_z = r_u32(owner + 0x230);
    w_u32(owner + 0x228, angle_x - 0x4000000);
    angle_x = r_u32(owner + 0x228);
    w_u32(owner + 0x20C, origin[0]);
    w_u32(owner + 0x210, origin[1]);
    flags = r_u32(owner + 0x3C);
    w_u32(owner + 0x218, 0);
    w_u32(owner + 0x220, 0);
    w_u32(owner + 0x21C, 0);
    w_u32(owner + 0x64, 0);
    w_u32(owner + 0x68, angle_x);
    w_u32(owner + 0x6C, angle_z);
    w_u32(owner + 0x3C, flags | 1);
    w_u32(owner + 0x214, origin[2]);
}
