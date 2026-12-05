#include "batch.h"

void sub_8005DA24(uint32 owner)
{
    sint16 aim[3];
    uint32 found = 0, state = 0, node, value, flags, mode, handle, target;
    uint32 camera, controller, root, heading, reference, delta, magnitude, input, product;
    uint32 first, second, x, y, z, created, effect;
    sint32 base_height, component, other_component, vertical, step;
    FUNCTION_MARKER(0x8005DA24, "LEVEL.BIN");
    flags = r_u32(owner + 0x18);
    if (!(flags & 1) && r_u32(owner + 0x5C)) {
        value = r_u32(owner + 0x38);
        w_u32(owner + 0x38, value | 0x2000);
    }
    level_sub_8003FBFC(owner);
    value = r_u32(owner + 0x22C);
    sub_8005C97C(owner, 8, value);
    level_sub_8003F8F0(owner);
    heading = level_sub_8005CBA8(8, owner);
    mode = r_u32(owner + 0x70);
    w_u32(owner + 0x22C, heading);
    if (mode) {
        node = r_u32(0x8009D64C);
        while (node) {
            value = r_u32(node + 8);
            if (value == 1) {
                state = r_u32(node + 0x388);
                value = r_u32(state);
                if (value & 0x4000) {
                    handle = r_u32(state + 0x1B0);
                    target = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
                    if (target == owner) { found = node; break; }
                }
            }
            node = r_u32(node + 4);
        }
        if (!found) {
            value = r_u32(owner + 0x3C);
            handle = r_u32(owner + 0x2C);
            w_u32(owner + 0x3C, value | 0x400);
            target = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
            value = r_u32(target + 0x10);
            w_u32(target + 0x10, value | 0x4000);
        } else {
            component = r_s16(found + 0x20A);
            other_component = r_s16(owner + 0x212);
            controller = r_u8(state + 0x152);
            base_height = other_component - (component + 95);
            flags = r_u32(owner + 0x18);
            root = r_u32(0x8009D638);
            camera = r_u32(root + 0x388);
            if (flags & 1) {
                handle = r_u32(owner + 0x2C);
                target = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
                value = r_u32(target + 0x10);
                w_u32(target + 0x10, value & 0xFFFFBFFF);
            }
            value = level_sub_8007570C(controller, 0);
            w_u32(owner + 0x60, value != 0);
            first = r_u32(owner + 0x74);
            second = r_u32(owner + 0x70);
            if (first != second) {
                value = base_height;
                value <<= 16;
                w_u32(camera + 0x94, base_height);
                w_u32(camera + 0x4C, value);
                w_u32(camera + 0x58, value);
                w_u32(camera + 0x98, base_height - 2);
                w_u32(camera + 0x28, value);
                w_u32(camera + 0x1C, value);
            }
            input = level_sub_80075A30(controller, 3, 1);
            if (!input && r_s8(0x80093B78)) input = sub_80075FB4(controller, 3, 1);
            if (input + 0x10000 > 0x20000) {
                value = r_u32(owner + 0x238);
                value = value * 3 + input;
                heading = r_u32(owner + 0x22C);
                value = (sint32)value >> 1;
                w_u32(owner + 0x22C, heading + value);
            } else {
                value = r_u32(owner + 0x238);
                heading = r_u32(owner + 0x22C);
                value = (sint32)value >> 4;
                w_u32(owner + 0x22C, heading + value);
            }
            node = r_u32(owner + 0x1C);
            node = r_u32(node + 4);
            reference = r_s16(node + 0x1A);
            reference <<= 16;
            while ((sint32)reference < -0x08000000) reference += 0x10000000;
            while ((sint32)reference > 0x08000000) reference -= 0x10000000;
            heading = r_u32(owner + 0x22C);
            while ((sint32)heading < -0x08000000) heading += 0x10000000;
            while ((sint32)heading > 0x08000000) heading -= 0x10000000;
            w_u32(owner + 0x22C, heading);
            delta = heading - reference;
            while ((sint32)delta < -0x08000000) delta += 0x10000000;
            while ((sint32)delta > 0x08000000) delta -= 0x10000000;
            magnitude = (sint32)delta < 0 ? 0 - delta : delta;
            if (magnitude > 0x02940000) {
                if ((sint32)delta < 0) w_u32(owner + 0x22C, reference - 0x02940000);
                else if ((sint32)delta > 0) w_u32(owner + 0x22C, reference + 0x02940000);
            }
            input = level_sub_80075A30(controller, 2, 0);
            if (!input && r_s8(0x80093B78 + controller)) {
                input = sub_80075FB4(controller, 2, 0);
                if (!input) input = level_sub_80076008(controller, 0, 2, 0);
            }
            step = (sint32)input >> 3;
            if (step) {
                if (step > 0x30000) step = 0x30000;
                if (step < -0x30000) step = -0x30000;
                value = r_u32(camera + 0x28);
                value += step;
                first = base_height - 60;
                first <<= 16;
                second = base_height + 110;
                second <<= 16;
                w_u32(camera + 0x28, value);
                if ((sint32)second < (sint32)value) w_u32(camera + 0x28, second);
                value = r_u32(camera + 0x28);
                if ((sint32)value < (sint32)first) w_u32(camera + 0x28, first);
            }
            component = r_s16(camera + 0x2E);
            other_component = r_s16(camera + 0x26);
            xport_gte_write_data(9, other_component);
            xport_gte_write_data(10, other_component);
            xport_gte_write_data(11, component);
            xport_gte_execute(0xA00428);
            vertical = r_s16(camera + 0x2A) - base_height;
            x = xport_gte_read_data(25);
            y = xport_gte_read_data(26);
            z = xport_gte_read_data(27);
            (void)y;
            value = SquareRoot0((sint32)(x + z));
            value = ratan2(vertical, (sint32)value);
            w_u32(owner + 0x228, (0 - value) << 16);
        }
    } else {
        flags = r_u32(owner + 0x18);
        if (flags & 1) {
            handle = r_u32(owner + 0x2C);
            target = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
            value = r_u32(target + 0x10);
            w_u32(target + 0x10, value | 0x4000);
        }
    }
    value = r_u32(owner + 0x60);
    if (!value) {
        w_u32(owner + 0x64, 0);
    } else {
        value = r_u32(owner + 0x64);
        if ((sint32)value > 0) {
            w_u32(owner + 0x64, value - 1);
        } else {
            mode = r_u32(owner + 0x70);
            if (mode) {
                created = level_sub_80045A78(owner, 0x94, 0x38, 0, 0, 0, 0, 0x50000, 0, 0, 0x13F4, 0, 0, 0);
                if (created) {
                    w_u32(created + 0x14, 0x08000450);
                    first = r_u32(created + 12);
                    second = r_u32(created + 16);
                    w_u32(created + 12, first | 0x2000);
                    w_u32(created + 16, second | 0x20);
                    value = sub_8001552C();
                    product = value * 100;
                    if (((sint32)product >> 15) >= 51) level_sub_80088040(owner, owner + 0x20C, 0xCCCC);
                }
                state = r_u32(found + 0x388);
                controller = r_u8(state + 0x152);
                sub_8004D8DC(controller, 0, 0xFF, 3, 1);
                handle = r_u32(state + 0xA0);
                target = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
                sub_80046C50(target, 5, 3);
                value = r_u32(0x80039CA8);
                w_u32(0x80039CA8, value + 1);
            } else {
                node = r_u32(0x8009D654);
                aim[0] = r_s16(node + 0x20E);
                first = r_u32(node + 0x2D4);
                second = r_u32(node + 0x210);
                value = second - ((sint32)first >> 1);
                aim[1] = (sint32)value >> 16;
                aim[2] = r_s16(node + 0x216);
                created = bullet_create_point_refs_native(owner, 0x94, 0x38, xport_host_ref(aim), 0, 0, 0, 0x50000, 0, 0, 0x13F4, 0, 0, 0);
                if (created) {
                    value = r_u32(created + 12);
                    w_u32(created + 0x14, 0x08000401);
                    w_u32(created + 12, value | 0x800);
                }
            }
            effect = r_u32(owner + 0x388);
            level_sub_8006DCA0(effect);
            value = sub_8001552C();
            product = value * 20;
            value = ((sint32)product >> 15) - 10;
            w_u32(owner + 0x78, value);
            value = sub_8001552C();
            product = value * 66;
            value = ((sint32)product >> 15) - 33;
            w_u32(owner + 0x7C, value);
            value = sub_8001552C();
            product = value * 40;
            value = ((sint32)product >> 15) - 20;
            first = r_u32(owner + 0x7C);
            w_u32(owner + 0x80, value);
            /* a failed shot has no projectile to receive recoil */
            if (created) {
                second = r_u32(created + 0x228);
                w_u32(created + 0x228, second + (first << 16));
                first = r_u32(owner + 0x80);
                second = r_u32(created + 0x22C);
                w_u32(created + 0x22C, second + (first << 16));
            }
            level_sub_80041CE8(1, 0xB, owner, 0x20000, 0, 0x10000, 0x1800, 0, 0, 2, 0);
            w_u32(owner + 0x64, 2);
            goto finish;
        }
    }
    w_u32(owner + 0x78, 0);
    w_u32(owner + 0x7C, 0);
    w_u32(owner + 0x80, 0);
finish:
    flags = r_u32(owner + 0x18);
    mode = r_u32(owner + 0x70);
    w_u32(owner + 0x5C, flags & 1);
    w_u32(owner + 0x74, mode);
}
