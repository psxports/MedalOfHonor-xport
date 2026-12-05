#include "batch.h"

static sint32 particle_spawn_spread(uint32 radius_address, sint32 initial_radius)
{
    uint32 random;
    sint32 radius;
    if (!initial_radius) return -initial_radius;
    random = sub_8001552C();
    radius = r_s16(radius_address);
    return (((sint32)random * (radius * 2)) >> 15) - radius;
}

void sub_8008F5B0(uint32 unused, uint32 particle, uint32 owner)
{
    uint32 state, random, bits;
    sint32 radius, base, value, first, second;
    FUNCTION_MARKER(0x8008F5B0, "LEVEL.BIN");

    state = r_u32(owner + 0x388);
    w_u8(particle, 3);
    w_u32(particle + 0x20, 0);
    radius = r_s16(state + 0xC);
    base = r_s16(state + 0x34);
    value = particle_spawn_spread(state + 0xC, radius);
    w_u32(particle + 0x24, (uint32)(base + value) << 16);
    first = r_s16(state + 0x36);
    second = r_s16(state + 0xE);
    w_u32(particle + 0x28, (uint32)(first + second) << 16);
    radius = r_s16(state + 0xC);
    base = r_s16(state + 0x38);
    value = particle_spawn_spread(state + 0xC, radius);
    w_u32(particle + 0x2C, (uint32)(base + value) << 16);
    radius = r_s16(state + 6);
    value = particle_spawn_spread(state + 6, radius);
    w_u32(particle + 0x30, (uint32)value << 16);
    radius = r_s16(state + 8);
    bits = 0x10000;
    if (radius) {
        random = sub_8001552C();
        radius = r_s16(state + 8);
        value = (((sint32)random * radius) >> 15) + 1;
        bits = (uint32)value << 16;
    }
    w_u32(particle + 0x34, bits);
    radius = r_s16(state + 0xA);
    value = particle_spawn_spread(state + 0xA, radius);
    w_u32(particle + 0x38, (uint32)value << 16);
    random = sub_8001552C();
    w_u16(particle + 8, (random * 3) >> 13);
    random = sub_8001552C();
    w_u16(particle + 0xA, random >> 3);
    w_u32(particle + 0x10, 0x50000);
    random = sub_8001552C();
    bits = (((random * 10) >> 15) + 20) << 16;
    w_u8(particle + 2, 45);
    w_u8(particle + 1, 45);
    w_u32(particle + 0x18, bits);
    w_u32(particle + 0x14, bits);
    w_u32(particle + 0x1C, 0x50000);
    w_u16(particle + 0xC, 120);
    w_u16(particle + 0xE, 120);
    random = sub_8001552C();
    value = ((random * 20) >> 15) + 8;
    w_u8(particle + 3, 255);
    w_u16(particle + 6, value);
    w_u16(particle + 4, 2);
}

void sub_8008F7E4(uint32 unused, uint32 particle, uint32 owner, uint32 lifetime)
{
    uint32 state, random, bits, color;
    sint32 radius, base, value, first, second;
    FUNCTION_MARKER(0x8008F7E4, "LEVEL.BIN");

    state = r_u32(owner + 0x388);
    w_u8(particle, 3);
    w_u32(particle + 0x20, 0x50000);
    radius = r_s16(state + 0x18);
    base = r_s16(state + 0x3C);
    value = particle_spawn_spread(state + 0x18, radius);
    w_u32(particle + 0x24, (uint32)(base + value) << 16);
    first = r_s16(state + 0x3E);
    second = r_s16(state + 0x1A);
    w_u32(particle + 0x28, (uint32)(first + second) << 16);
    radius = r_s16(state + 0x18);
    base = r_s16(state + 0x40);
    value = particle_spawn_spread(state + 0x18, radius);
    w_u32(particle + 0x2C, (uint32)(base + value) << 16);
    radius = r_s16(state + 0x12);
    value = particle_spawn_spread(state + 0x12, radius);
    w_u32(particle + 0x30, (uint32)value << 16);
    radius = r_s16(state + 0x14);
    bits = 0;
    if (radius) {
        random = sub_8001552C();
        radius = r_s16(state + 0x14);
        value = ((sint32)random * radius) >> 15;
        bits = (uint32)value << 16;
    }
    w_u32(particle + 0x34, bits);
    radius = r_s16(state + 0x16);
    value = particle_spawn_spread(state + 0x16, radius);
    w_u32(particle + 0x38, (uint32)value << 16);
    random = sub_8001552C();
    value = (sint32)((random * 50) >> 15) - 25;
    w_u16(particle + 8, value);
    random = sub_8001552C();
    w_u16(particle + 0xA, random >> 3);
    w_u32(particle + 0x10, 0x140000);
    w_u32(particle + 0x18, 0x400000);
    w_u32(particle + 0x14, 0x400000);
    w_u8(particle + 2, 5);
    w_u8(particle + 1, 5);
    random = sub_8001552C();
    w_u32(particle + 0x1C, (((random * 2) >> 15) + 3) << 16);
    random = sub_8001552C();
    w_u16(particle + 0xC, (((random * 100) >> 15) + 35) * 2);
    random = sub_8001552C();
    w_u16(particle + 0xE, (((random * 100) >> 15) + 35) * 2);
    w_u16(particle + 6, lifetime);
    color = r_u8(state + 0x1C);
    w_u16(particle + 4, 1);
    w_u8(particle + 3, color);
}

static void particle_drag(uint32 address, uint32 velocity, uint32 threshold)
{
    uint32 magnitude = velocity, value;
    if ((sint32)velocity < 0) magnitude = 0 - magnitude;
    if ((sint32)threshold < (sint32)magnitude) {
        value = (sint32)velocity > 0 ? velocity - threshold : velocity + threshold;
        w_u32(address, value);
    } else w_u32(address, 0);
}

uint32 sub_8008FA60(uint32 owner, uint32 group)
{
    uint32 particle = group + 0x20, index = 0, count, value, other, phase;
    uint32 acceleration, vx, vy, vz, px, py, pz, threshold, flags, remaining, random;
    sint32 delay, offset;
    FUNCTION_MARKER(0x8008FA60, "LEVEL.BIN");
    w_u8(group, 2);
    while (index < r_u8(group + 1)) {
        delay = r_s16(particle + 6);
        count = r_u16(particle + 6);
        if (delay) {
            w_u16(particle + 6, count - 1);
            w_u8(group, 1);
            goto next_particle;
        }
        acceleration = r_u32(group + 0xC);
        if (acceleration) {
            value = r_u32(particle + 0x34);
            w_u32(particle + 0x34, value + acceleration);
        }
        px = r_u32(particle + 0x24);
        vx = r_u32(particle + 0x30);
        vy = r_u32(particle + 0x34);
        vz = r_u32(particle + 0x38);
        w_u32(particle + 0x24, px + vx);
        py = r_u32(particle + 0x28);
        pz = r_u32(particle + 0x2C);
        w_u32(particle + 0x2C, pz + vz);
        w_u32(particle + 0x28, py + vy);
        threshold = r_u32(group + 8);
        particle_drag(particle + 0x38, vz, threshold);
        vx = r_u32(particle + 0x30);
        threshold = r_u32(group + 8);
        particle_drag(particle + 0x30, vx, threshold);
        value = r_u16(particle + 0xA);
        other = r_u16(particle + 8);
        w_u16(particle + 0xA, value + other);
        phase = r_u8(particle);
        if (phase == 3) {
            value = r_u32(particle + 0x20);
            other = r_u32(particle + 0x10);
            threshold = r_u32(particle + 0x18);
            value += other;
            w_u32(particle + 0x20, value);
            if ((sint32)value >= (sint32)threshold) {
                w_u8(particle, 4);
                value = r_u32(particle + 0x18);
                w_u32(particle + 0x20, value);
            }
            w_u8(group, 1);
        } else if (phase == 4) {
            value = r_u8(particle + 2) - 1;
            w_u8(particle + 2, value);
            if (!(value & 255)) {
                w_u8(particle, 5);
                if (r_u16(particle + 4) & 1) {
                    random = sub_8001552C();
                    offset = (sint32)((random * 20) >> 15) - 10;
                    value = r_u16(particle + 0xC);
                    w_u16(particle + 0xC, value + offset);
                    random = sub_8001552C();
                    offset = (sint32)((random * 20) >> 15) - 10;
                    value = r_u16(particle + 0xE);
                    w_u16(particle + 0xE, value + offset);
                }
            }
            w_u8(group, 1);
        } else if (phase == 5) {
            value = r_u32(particle + 0x20);
            other = r_u32(particle + 0x1C);
            value -= other;
            w_u32(particle + 0x20, value);
            if ((sint32)value <= 0) {
                w_u8(particle, 6);
                remaining = r_u8(particle + 3);
                w_u32(particle + 0x20, 0);
                if (remaining) {
                    if (remaining != 255) w_u8(particle + 3, remaining - 1);
                    flags = r_u16(particle + 4);
                    remaining = r_u8(particle + 3);
                    if (flags & 1) sub_8008F7E4(group, particle, owner, 0);
                    else sub_8008F5B0(group, particle, owner);
                    w_u8(particle + 3, remaining);
                }
            }
            if (r_u16(particle + 4) & 1) {
                value = r_u32(particle + 0x34);
                w_u32(particle + 0x34, value - 0x8000);
            }
            w_u8(group, 1);
        }
        if (r_u16(particle + 4) & 1) {
            phase = r_u8(particle);
            if (phase != 6 && phase != 5) {
                random = sub_8001552C();
                other = ((random * 4) >> 15) + 12;
                value = r_u16(particle + 0xC);
                if (value < 170) w_u16(particle + 0xC, value + other);
                value = r_u16(particle + 0xE);
                if (value < 170) w_u16(particle + 0xE, value + other);
            }
        }
next_particle:
        ++index;
        particle += 60;
    }
    return 1;
}
