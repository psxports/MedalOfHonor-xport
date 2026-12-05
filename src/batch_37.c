#include "batch.h"
#include "game_draft_signatures.h"
#include "xport_trace.h"

/* complete LEVEL MIPS and Ghidra: 80050E34 (243 words), 80051200 (130 words) */
static uint32 particle_wrap_angle(uint32 angle)
{
    while ((sint32)angle < -0x08000000) angle += 0x10000000;
    while ((sint32)angle > 0x08000000) angle -= 0x10000000;
    return angle;
}

static uint32 particle_random_offset(uint32 twice_range, uint32 center)
{
    uint32 value = 0 - center, product;
    if (twice_range) {
        product = sub_8001552C() * twice_range;
        value += (uint32)((sint32)product >> 15);
    }
    return value;
}

uint32 sub_80050E34(uint32 state, sint32 floor_limit)
{
    uint32 x, y, z, timer, spin_x, spin_y, spin_z, angle_x, angle_y, angle_z;
    uint32 velocity_x, velocity_y, velocity_z, friction, gravity, flags, count, maximum;
    uint32 result = 0, query_output[2];
    sint32 floor;
    FUNCTION_MARKER(0x80050E34, "LEVEL.BIN");
    x = r_u32(state + 0x3C); y = r_u32(state + 0x40); z = r_u32(state + 0x44);
    w_u32(state + 0x48, x); w_u32(state + 0x4C, y); w_u32(state + 0x50, z);
    timer = r_u32(state + 4) - 1;
    w_u32(state + 4, timer);
    if ((sint32)timer <= 0) {
        floor = surface_floor_native(state + 0x3C, xport_guest_ref(0), 1,
            xport_host_ref(query_output), 0, 0);
        angle_x = r_u32(state + 0x60);
        w_u32(state + 0x40, ((uint32)floor << 16) - 0xF0000);
        angle_x = particle_wrap_angle(angle_x);
        angle_y = r_u32(state + 0x64);
        w_u32(state + 0x60, angle_x);
        angle_y = particle_wrap_angle(angle_y);
        angle_z = r_u32(state + 0x68);
        w_u32(state + 0x64, angle_y);
        angle_z = particle_wrap_angle(angle_z);
        flags = r_u32(state);
        w_u32(state + 0x68, angle_z);
        w_u32(state + 4, 0);
        w_u32(state, (flags | 0x14) & 0xFFFFFFFD);
        return 0;
    }

    angle_x = r_u32(state + 0x60);
    spin_x = r_u32(state + 0x54); spin_y = r_u32(state + 0x58); spin_z = r_u32(state + 0x5C);
    w_u32(state + 0x60, angle_x + spin_x);
    angle_y = r_u32(state + 0x64); angle_z = r_u32(state + 0x68);
    w_u32(state + 0x68, angle_z + spin_z);
    velocity_x = r_u32(state + 0x30); x = r_u32(state + 0x3C);
    w_u32(state + 0x64, angle_y + spin_y);
    friction = r_u32(state + 0x1C);
    x += (sint32)velocity_x > 0 ? velocity_x - friction : velocity_x + friction;
    y = r_u32(state + 0x40); velocity_y = r_u32(state + 0x34);
    w_u32(state + 0x3C, x);
    z = r_u32(state + 0x44); velocity_z = r_u32(state + 0x38);
    w_u32(state + 0x40, y + velocity_y);
    friction = r_u32(state + 0x1C);
    z += (sint32)velocity_z > 0 ? velocity_z - friction : velocity_z + friction;
    w_u32(state + 0x44, z);
    floor = surface_floor_native(state + 0x3C, xport_guest_ref(0), 1,
        xport_host_ref(query_output), 0, 0);
    if ((sint16)floor == -32767) {
        x = r_u32(state + 0x48); y = r_u32(state + 0x4C); z = r_u32(state + 0x50);
        w_u32(state + 0x3C, x); w_u32(state + 0x40, y); w_u32(state + 0x44, z);
        velocity_x = r_u32(state + 0x30); velocity_z = r_u32(state + 0x38);
        w_u32(state + 0x30, 0 - velocity_x); w_u32(state + 0x38, 0 - velocity_z);
    }
    velocity_y = r_u32(state + 0x34); gravity = r_u32(state + 0x20);
    velocity_y += gravity;
    w_u32(state + 0x34, velocity_y);
    if ((sint32)velocity_y > 0x004B0000) w_u32(state + 0x34, 0x004B0000);
    y = r_u32(state + 0x40);
    if (floor_limit >= (sint32)y) return 0;

    count = r_u32(state + 0x10); maximum = r_u32(state + 0x0C);
    w_u32(state + 0x40, floor_limit);
    if ((sint32)count < (sint32)maximum) {
        result = 1;
        gravity = r_u32(state + 0x20); velocity_y = r_u32(state + 0x34);
        w_u32(state + 0x20, (sint32)gravity >> 1);
        velocity_x = r_u32(state + 0x30);
        w_u32(state + 0x34, 0 - (uint32)((sint32)velocity_y >> 2));
        spin_x = r_u32(state + 0x54);
        w_u32(state + 0x30, (sint32)velocity_x >> 2);
        velocity_z = r_u32(state + 0x38);
        w_u32(state + 0x54, 0 - (uint32)((sint32)spin_x >> 2));
        w_u32(state + 0x38, (sint32)velocity_z >> 2);
        friction = r_u32(state + 0x1C); spin_z = r_u32(state + 0x5C);
        w_u32(state + 0x1C, (sint32)friction >> 2);
        spin_y = r_u32(state + 0x58);
        w_u32(state + 0x58, (sint32)spin_y >> 2);
        count = r_u32(state + 0x10);
        w_u32(state + 0x5C, 0 - (uint32)((sint32)spin_z >> 2));
        w_u32(state + 0x10, count + 1);
    } else {
        w_u32(state + 4, 0);
    }
    velocity_x = r_u32(state + 0x30);
    if ((sint32)velocity_x < 0) velocity_x = 0 - velocity_x;
    if ((sint32)velocity_x > 0xFFFF) return result;
    velocity_z = r_u32(state + 0x38);
    if ((sint32)velocity_z < 0) velocity_z = 0 - velocity_z;
    if ((sint32)velocity_z > 0xFFFF) return result;
    w_u32(state + 4, 0);
    return result;
}

void sub_80051200(uint32 state, uint32 owner, sint32 speed, uint32 vertical_velocity,
    uint32 lifetime, uint32 friction, uint32 unused, uint32 gravity,
    uint32 max_bounces, uint32 spin_range, uint32 flags)
{
    uint32 velocity_x, velocity_z, x, y, z, previous_x, previous_y, previous_z;
    uint32 half_speed, twice_range, product_x, product_z, index, spin;
    FUNCTION_MARKER(0x80051200, "LEVEL.BIN");

    flags &= 0xE0000000;
    if (flags & 0x20000000) {
        vertical_velocity = 0; velocity_x = 0; velocity_z = 0;
        w_u32(state + 0x0C, r_u32(state + 0x0C) - 1);
    } else if (speed == -1) {
        x = r_u32(state + 0x3C); previous_x = r_u32(state + 0x48);
        y = r_u32(state + 0x40); z = r_u32(state + 0x44);
        previous_y = r_u32(state + 0x4C); previous_z = r_u32(state + 0x50);
        velocity_x = x - previous_x; vertical_velocity = y - previous_y; velocity_z = z - previous_z;
    } else {
        half_speed = speed >> 16;
        if ((sint32)flags < 0) {
            twice_range = half_speed << 1;
            velocity_x = particle_random_offset(twice_range, half_speed) << 16;
            velocity_z = particle_random_offset(twice_range, half_speed) << 16;
        } else {
            product_x = r_s16(owner + 0x344) * (sint32)half_speed;
            product_z = r_s16(owner + 0x350) * (sint32)half_speed;
            velocity_x = (uint32)((sint32)product_x >> 12) << 16;
            velocity_z = (uint32)((sint32)product_z >> 12) << 16;
        }
    }
    w_u32(state + 0x30, velocity_x);
    w_u32(state + 0x34, vertical_velocity);
    w_u32(state + 0x38, velocity_z);
    if (!(flags & 0x20000000)) {
        twice_range = spin_range << 1;
        for (index = 0; index < 3; ++index) {
            spin = particle_random_offset(twice_range, spin_range);
            w_u32(state + 0x54 + index * 4, spin);
        }
    }
    w_u32(state + 4, lifetime);
    w_u32(state + 0x1C, friction);
    w_u32(state + 0x20, gravity);
    w_u32(state + 0x10, 0);
    w_u32(state + 0x0C, max_bounces);
}
