#include "batch.h"
#include "xport_trace.h"

/* complete LEVEL MIPS and Ghidra: 80052084 (216 words), 800523E4 (334 words) */
void sub_80052084(uint32 owner, uint32 state, uint32 bone, uint32 simple_effect, uint32 effect)
{
    uint32 position[3], offset = bone * 72, pointer, setting, mode, random;
    uint32 kind, duration, first, second, third, scale, choice;
    FUNCTION_MARKER(0x80052084, "LEVEL.BIN");
    pointer = r_u32(owner + 0x304); position[0] = r_u32(pointer + offset + 0x20) << 16;
    pointer = r_u32(owner + 0x304); position[1] = r_u32(pointer + offset + 0x24) << 16;
    pointer = r_u32(owner + 0x304); position[2] = r_u32(pointer + offset + 0x28) << 16;
    setting = r_u8(0x80093A05);
    if (setting == 0) {
        mode = r_u32(state);
        if (mode == 1 || mode == 4 || mode == 8) w_u32(state, 2);
    } else if (setting == 1) {
        mode = r_u32(state);
        if (mode == 4 || mode == 8) w_u32(state, 1);
    }
    mode = r_u32(state);
    switch (mode) {
    case 1:
        setting = r_u8(0x80093A05);
        random = sub_8001552C();
        if (setting == 1) {
            kind = 11; duration = 25; first = 8; second = 10;
            third = (random * 10 >> 15) + 15;
        } else {
            kind = 15; duration = 35; first = 10; second = 12;
            third = (random * 15 >> 15) + 20;
        }
        spread_particle_position_refs_native(effect, xport_host_ref(position), kind, duration,
            first, second, third, 0x10000, 4);
        w_u32(state, 0);
        return;
    case 2:
        simple_particle_position_refs_native(simple_effect, xport_host_ref(position));
        w_u32(state, 0);
        return;
    case 4:
        random = sub_8001552C(); choice = random * 100 >> 15;
        random = sub_8001552C(); first = (random * 8 >> 15) + 6;
        random = sub_8001552C(); second = (random * 18 >> 15) + 6;
        random = sub_8001552C(); third = (random * 15 >> 15) + 15;
        duration = choice < 70 ? 20 : 500;
        kind = 1; scale = 0x60000;
        break;
    case 8:
        random = sub_8001552C(); choice = random * 100 >> 15;
        random = sub_8001552C(); third = (random * 10 >> 15) + 5;
        if (choice < 80) {
            duration = 15; first = 6; second = 8; kind = 5; scale = 0x10000;
        } else {
            random = sub_8001552C(); first = (random * 8 >> 15) + 6;
            random = sub_8001552C(); second = (random * 18 >> 15) + 6;
            duration = 500; kind = 1; scale = 0x60000;
        }
        break;
    default:
        return;
    }
    spread_particle_position_refs_native(effect, xport_host_ref(position), kind, duration,
        first, second, third, scale, 4);
}

void sub_800523E4(uint32 owner, uint32 flags, uint32 parameters, uint32 bone)
{
    SVECTOR point;
    uint32 list, index = 0, offset = 4, part, state, pointer, player, first, second;
    uint32 projectile, model_bone, distance, speed, angle, row;
    uint32 lifetime, friction, unused, gravity, maximum, spin, velocity;
    sint32 initial_speed;
    FUNCTION_MARKER(0x800523E4, "LEVEL.BIN");
    list = r_u32(owner + 0x388) + 0x18;
    while ((sint32)index < r_s32(list)) {
        if (!(flags >> (index & 31) & 1)) goto next;
        part = list + offset;
        state = r_u32(part);
        if (state & 6) goto next;
        if (flags & 0x10000000) {
            w_u32(part + 8, bone);
            goto next;
        }
        if (flags & 0x08000000) {
            w_u32(part, (state & 0xFFFFFFFE) | 0x20);
            goto next;
        }
        if (flags & 0x04000000) {
            w_u32(part, (state | 1) & 0xFFFFFFDF);
            goto next;
        }
        if ((flags & 0x20000000) && (1U << (index & 31)) == 4) {
            if (!(state & 1)) goto next;
            model_bone = r_u32(part + 8);
            projectile = sub_80045808(owner, 0x61282777, model_bone, model_bone, 90, 0, 0, 0, 0);
            if (projectile) {
                w_u32(projectile + 0x21C, 0xFFFF0000);
                w_u32(projectile + 0x14, 0x08000451);
            }
            goto detached;
        }
        if (flags & 0x02000000) {
            if (!(r_u32(part) & 1)) goto next;
            pointer = r_u32(part + 0x9C);
            if (r_u32(pointer) != 0x61282777) goto next;
            player = r_u32(0x8009D654);
            point.vx = r_s16(player + 0x20E);
            first = r_u32(player + 0x2D4); second = r_u32(player + 0x210);
            point.vy = (sint32)(second - (uint32)((sint32)first >> 1)) >> 16;
            point.vz = r_s16(player + 0x216);
            distance = sub_80050658(owner, player) - 700;
            if ((sint32)distance < 0) distance = 0;
            speed = (distance >> 4) + 30;
            if (speed >= 101) speed = 100;
            if (distance >= 2001 || distance >= 1301) speed += 5;
            model_bone = r_u32(part + 8);
            /* the constructor's fixed 13f3 resource ignores the explicit point */
            projectile = sub_80045808(owner, 0x61282777, model_bone, model_bone, 90, speed, 0, 0, 0);
            if (projectile) {
                w_u32(projectile + 0x14, 0x08000451);
                w_u32(projectile + 0x21C, 0xFFE20000);
                if (distance >= 2001) w_u32(projectile + 0x21C, 0xFFDD0000);
            }
            goto detached;
        }
        if (flags & 0x01000000) {
            if (!(r_u32(part) & 1)) goto next;
            pointer = r_u32(part + 0x9C);
            if (r_u32(pointer) != 0x61282777) goto next;
            player = r_u32(0x8009D654);
            first = r_s16(owner + 0x20E); second = r_s16(player + 0x20E);
            point.vy = 0; point.vx = second - first;
            first = r_s16(player + 0x216); second = r_s16(owner + 0x216);
            point.vz = first - second;
            attachment_normalize_native(&point);
            angle = ratan2(point.vx, point.vz);
            player = r_u32(0x8009D654);
            distance = sub_80050658(owner, player) - 700;
            if ((sint32)distance < 0) distance = 0;
            speed = (distance >> 4) + 50;
            if (speed >= 151) speed = 150;
            model_bone = r_u32(part + 8);
            projectile = sub_80045808(owner, 0x61282777, model_bone, model_bone, 90, speed, 0, 0, 0);
            if (projectile) {
                w_u32(projectile + 0x22C, angle << 16);
                w_u32(projectile + 0x14, 0x08000451);
            }
            goto detached;
        }
        if (r_u32(part) & 0x20) goto next;
        if (!r_u32(part + 8)) {
            row = bone * 72;
            pointer = r_u32(owner + 0x304); first = r_u32(pointer + row + 0x20);
            w_u32(part + 0x3C, first << 16);
            pointer = r_u32(owner + 0x304); first = r_u32(pointer + row + 0x24);
            w_u32(part + 0x40, first << 16);
            pointer = r_u32(owner + 0x304); first = r_u32(pointer + row + 0x28);
            w_u32(part + 0x44, first << 16);
        } else {
            sub_80051408(part, part + 0x60);
            w_u32(part + 8, 0);
        }
        first = r_u32(parameters + 0x20);
        if (first) {
            pointer = r_u32(part + 0x9C);
            if (r_u32(pointer) != first) {
                sub_8006B234(part + 0x94, 0, 0);
                first = r_u32(parameters + 0x20);
                level_sub_8006B1C4(part + 0x94, first, 0x156, 0);
            }
        }
        lifetime = r_u32(parameters); player = r_u32(0x8009D654);
        friction = r_u32(parameters + 8); unused = r_u32(parameters + 0x18);
        gravity = r_u32(parameters + 0x0C); maximum = r_u32(parameters + 4);
        spin = r_u32(parameters + 0x1C);
        initial_speed = r_s32(parameters + 0x10); velocity = r_u32(parameters + 0x14);
        sub_80051200(part, player, initial_speed, velocity, lifetime, friction, unused, gravity, maximum, spin, flags);
        level_sub_8006D84C(part + 0xE8, 0);
        state = r_u32(part);
        w_u32(part + 0xEC, 0);
        w_u32(part, state | 3);
        goto next;
detached:
        state = r_u32(part);
        w_u32(part, (state | 0x20) & 0xFFFFFFFE);
next:
        parameters += 0x3C; offset += 0x144; ++index;
    }
}
