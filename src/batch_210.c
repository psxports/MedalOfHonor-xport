#include "batch.h"

/* original LEVEL.BIN, full Ghidra baseline and 415 MIPS instructions reviewed */
void level_sub_8007CF4C(uint32 owner, uint32 first_bone, uint32 second_bone,
    uint32 trigger, uint32 parameter5)
{
    uint32 state, counter, threshold, weapon, value, magnitude, identity, model;
    uint32 point_a = 0u, point_b = 0u, projectile, flags, first, second, third;
    uint32 endpoint[3], hit_point[2], distance;
    uint32 x_distance, z_distance, metric, index, product, candidate, nearest_object;
    uint32 table, slot;
    sint32 dx, dz, nearest_distance, sample, bank;
    uint16 orientation[3];
    uint8 normal[8], material[40];
    SVECTOR direction;

    FUNCTION_MARKER(0x8007CF4Cu, "LEVEL.BIN");
    state = r_u32(owner + 0x388u);
    if (trigger & 0xFFu) {
        slot = (uint32)(sint32)r_s8(state + 0x54u);
        if (r_s16(state + slot * 2u + 0x66u)) {
            counter = r_u32(state + 0x124u);
            if (counter) goto advance;
            sub_8005C97C(owner, 0x10u, 1u);
            if ((sint32)parameter5 < 12) {
                level_sub_8003F454(owner, 12, 1u, 0u);
                weapon = r_u8(state + 0x55u);
                value = weapon == 10u ? 18u : 8u;
            } else {
                level_sub_8003F454(owner, 14, 1u, 0u);
                weapon = r_u8(state + 0x55u);
                value = weapon == 10u ? 15u : 8u;
            }
            w_u32(state + 0x120u, value);
            value = r_u32(state + 0x40u);
            w_u32(state + 0x124u, 1u);
            magnitude = (sint32)value < 0 ? 0u - value : value;
            w_u32(state + 0x44u, value);
            w_u32(state + 0x48u, magnitude);
            sub_800467EC(owner);
        }
    }
    counter = r_u32(state + 0x124u);
    if (!counter) return;
advance:
    threshold = r_u32(state + 0x120u);
    w_u32(state + 0x124u, counter + 1u);
    if ((sint32)counter < (sint32)threshold) return;

    weapon = r_u8(state + 0x55u);
    identity = weapon == 10u ? 0x61282777u : 0x55A51DABu;
    model = r_u32(owner + 0x100u);
    if (r_u32(model + 0x84u)) {
        model = r_u32(model + 8u);
        point_a = model + 0xD8u;
        point_b = model + 0xE0u;
        first_bone = (uint32)(sint32)r_s16(model + 0xD4u);
        second_bone = (uint32)(sint32)r_s16(model + 0xD6u);
    }
    value = mission_stats.shots;
    mission_stats.shots = value + 1u;
    projectile = sub_80045808(owner, identity, first_bone, second_bone,
        90u, parameter5 * 2u + 55u, 0u, point_a, point_b);
    if (projectile) {
        weapon = r_u8(state + 0x55u);
        w_u32(projectile + 8u, 0x13F3u);
        flags = r_u32(projectile + 0xCu);
        w_u32(projectile + 0x14u, 0x08000451u);
        w_u16(projectile + 0x3CAu, (uint16)weapon);
        w_u32(projectile + 0xCu, flags | 0x80000000u);
        first = r_u32(owner + 0x208u);
        second = r_u32(projectile + 0x210u);
        if ((sint32)first < (sint32)second) {
            w_u32(projectile + 0x210u, first - 0x200000u);
            value = r_u32(projectile + 0x21Cu);
            if ((sint32)value > 0x370000) w_u32(projectile + 0x21Cu, 0x370000u);
        }
        orientation[0] = r_u16(projectile + 0x344u);
        orientation[1] = r_u16(projectile + 0x34Au);
        orientation[2] = r_u16(projectile + 0x350u);
        dx = r_s16(projectile + 0x20Eu);
        dx -= r_s16(owner + 0x20Eu);
        dz = r_s16(projectile + 0x216u);
        dz -= r_s16(owner + 0x216u);
        dx = (sint16)dx;
        dz = (sint16)dz;
        hit_point[0] = (uint16)dx;
        hit_point[1] = (uint16)dz;
        x_distance = (uint32)(dx < 0 ? -dx : dx);
        z_distance = (uint32)(dz < 0 ? -dz : dz);
        metric = x_distance >= z_distance ? x_distance + (z_distance >> 2)
            : z_distance + (x_distance >> 2);
        distance = metric;
        for (index = 0u; index < 3u; ++index) {
            product = (0u - (uint32)(sint32)(sint16)orientation[index]) * metric;
            value = r_u32(projectile + 0x20Cu + index * 4u);
            endpoint[index] = value + ((uint32)((sint32)product >> 12) << 16);
        }

        value = level_ray_query_native(xport_guest_ref(projectile + 0x20Cu),
            xport_host_ref(endpoint), xport_host_ref(normal), xport_host_ref(hit_point),
            xport_host_ref(&distance), xport_host_ref(material), 0u);
        if ((sint32)value >= 0) {
            first = (uint16)hit_point[0];
            second = hit_point[0] >> 16;
            third = (uint16)hit_point[1];
            w_u32(projectile + 0x20Cu,
                (uint32)((sint16)first + ((sint16)orientation[0] * -5 >> 10)) << 16);
            w_u32(projectile + 0x210u,
                (uint32)((sint16)second + ((sint16)orientation[1] * -5 >> 10)) << 16);
            w_u32(projectile + 0x214u,
                (uint32)((sint16)third + ((sint16)orientation[2] * -5 >> 10)) << 16);
            first = r_u32(owner + 0x208u);
            second = r_u32(projectile + 0x210u);
            if ((sint32)first < (sint32)second)
                w_u32(projectile + 0x210u, first - 0x200000u);
        }
        w_u32(projectile + 0x258u, endpoint[0]);
        w_u32(projectile + 0x25Cu, endpoint[1]);
        w_u32(projectile + 0x260u, endpoint[2]);
        first = r_u32(projectile + 0x20Cu);
        second = r_u32(projectile + 0x258u);
        direction.vx = (sint16)((first - second) >> 16);
        first = r_u32(projectile + 0x210u);
        second = r_u32(projectile + 0x25Cu);
        direction.vy = (sint16)((first - second) >> 16);
        first = r_u32(projectile + 0x214u);
        second = r_u32(projectile + 0x260u);
        direction.vz = (sint16)((first - second) >> 16);
        xport_gte_write_data(9u, (uint16)direction.vx);
        xport_gte_write_data(10u, (uint16)direction.vy);
        xport_gte_write_data(11u, (uint16)direction.vz);
        xport_gte_execute(0xA00428u);
        (void)xport_gte_read_data(25u);
        (void)xport_gte_read_data(26u);
        (void)xport_gte_read_data(27u);
        VectorNormalSS(&direction, &direction);
        nearest_distance = 999999999;
        nearest_object = 0u;
        candidate = r_u32(0x8009D64Cu);
        while (candidate) {
            flags = r_u32(candidate + 0xCu);
            if (!(flags & 0x20080000u) && !(r_u32(candidate + 0x10u) & 6u)) {
                value = r_u32(projectile + 0x14u);
                if ((value & flags) && candidate != projectile && candidate != owner
                    && !(flags & 0x08000000u)) {
                    if (sphere_line_native_direction(projectile, candidate, &direction, &distance)
                        && (sint32)distance < nearest_distance) {
                        nearest_distance = (sint32)distance;
                        nearest_object = candidate;
                    }
                }
            }
            candidate = r_u32(candidate + 4u);
        }
        if (nearest_object) {
            w_u32(projectile + 0x20Cu, endpoint[0]);
            w_u32(projectile + 0x210u, endpoint[1]);
            w_u32(projectile + 0x214u, endpoint[2]);
            sub_8006A76C(projectile);
            sub_8004D43C(projectile);
        }
    }
    if (!(player_progress.active_cheats & 0x40u)) {
        slot = (uint32)(sint32)r_s8(state + 0x54u);
        value = r_u16(state + slot * 2u + 0x66u);
        w_u16(state + slot * 2u + 0x66u, (uint16)(value - 1u));
    }
    weapon = r_u8(state + 0x55u);
    table = 0x80093640u + weapon * 68u;
    sample = r_s16(table + 0x14u);
    if (sample >= 0) {
        bank = r_s16(table + 0x16u);
        if (bank < 0) {
            model = r_u32(owner + 0x100u);
            model = r_u32(model + 8u);
            bank = r_s16(model + 0xC8u);
        }
        level_play_voice((uint32)bank, sample, owner, 0x20000u, 0u,
            0x10000u, 0x1800u, 0u, 0u, 0u, 0u);
    }
    w_u32(state + 0x124u, 0u);
}
