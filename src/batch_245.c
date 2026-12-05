#include "batch.h"

static void player_contact_axis(uint32 owner_position, uint32 other_position,
    uint32 separation, uint32 strength)
{
    uint32 adjustment, value;
    if ((sint32)separation > 0)
    {
        adjustment = strength - ((sint32)separation >> 1);
        if ((sint32)adjustment > 0x320000) adjustment = 0x320000;
        value = r_u32(owner_position); w_u32(owner_position, value + adjustment);
        value = r_u32(other_position); w_u32(other_position, value - adjustment);
    }
    else
    {
        adjustment = strength + ((sint32)separation >> 1);
        if ((sint32)adjustment > 0x320000) adjustment = 0x320000;
        value = r_u32(owner_position); w_u32(owner_position, value - adjustment);
        value = r_u32(other_position); w_u32(other_position, value + adjustment);
    }
}

uint32 level2p_sub_80078958(uint32 owner, uint32 other)
{
    SVECTOR direction, normal;
    uint32 flags, kind, pointer, first, second, dx, dz, ax, az, minimum, distance;
    uint32 quotient, product, strength_x, strength_z, value, position;
    sint32 divisor, overlap, radius, scaled;

    FUNCTION_MARKER(0x80078958, "LEVEL2P.BIN");
    flags = r_u32(other + 0xC);
    if (flags & 1)
    {
        if (owner == r_u32(0x80099440)) return 0;
        if (r_u32(owner + 0xC) & 0x20000000) return 0;
        if (flags & 0x20000000) return 0;
        first = r_u32(owner + 0x20C); second = r_u32(other + 0x20C); dx = first - second;
        first = r_u32(owner + 0x214); second = r_u32(other + 0x214); dz = first - second;
        ax = dx; az = dz;
        if ((sint32)ax < 0) ax = 0 - ax;
        if ((sint32)az < 0) az = 0 - az;
        minimum = (sint32)ax < (sint32)az ? ax : az;
        distance = ax + az - ((sint32)minimum >> 1);
        if ((sint32)distance > 0x12C0000) return 0;
        divisor = (sint32)distance >> 16;
        if (!divisor)
        {
            draft_fail_fast("MIPS BREAK division by zero", 0x80078A44);
            return 0;
        }
        quotient = 0x9600 / divisor;
        product = ((sint32)dx >> 2) * quotient;
        first = sub_8001DB60(product);
        product = ((sint32)dz >> 2) * quotient;
        second = sub_8001DB60(product);
        strength_x = ((sint32)first >> 6) + ((sint32)first >> 10);
        strength_z = ((sint32)second >> 6) + ((sint32)second >> 10);
        player_contact_axis(owner + 0x1F0, other + 0x1F0, dx, strength_x);
        player_contact_axis(owner + 0x1F8, other + 0x1F8, dz, strength_z);
        return 1;
    }
    kind = r_u32(other + 8);
    if (kind == 0x1402 || kind == 0x1405)
    {
        pointer = r_u32(other + 0x100);
        if (r_u32(pointer + 0x6C) == 0x80)
        {
            first = r_s16(other + 0x20E);
            second = r_s16(owner + 0x20E);
            direction.vy = 0;
            direction.vx = (sint16)(first - second);
            first = r_s16(other + 0x216);
            second = r_s16(owner + 0x216);
            direction.vz = (sint16)(first - second);
            direction.pad = 0;
            ax = direction.vx; az = direction.vz;
            if ((sint32)ax < 0) ax = 0 - ax;
            if ((sint32)az < 0) az = 0 - az;
            distance = ax >= az ? ax + (az >> 2) : az + (ax >> 2);
            overlap = r_s16(other + 0x2EC);
            radius = r_s16(owner + 0x2EC);
            overlap = overlap + radius - (sint32)distance;
            if (overlap <= 0) return 0;
            xport_gte_bind_normalization_profile(psx_addr(0x8002DCBC, 512), -64, 256, 0);
            VectorNormalSS(&direction, &direction);
            if (overlap >= 66) overlap = 65;
            scaled = -direction.vx * overlap;
            position = r_u32(owner + 0x1F0);
            value = scaled >> 12;
            w_u32(owner + 0x1F0, position + (value << 16));
            scaled = -direction.vz * overlap;
            position = r_u32(owner + 0x1F8);
            w_u32(owner + 0x200, 0);
            w_u32(owner + 0x218, 0);
            w_u32(owner + 0x220, 0);
            value = scaled >> 12;
            w_u32(owner + 0x1F8, position + (value << 16));
            return 1;
        }
    }
    /* todo: bind the borrowed output-only normal adapter during integration */
    if (!contact_native_normal(owner, other, &normal, 0)) return 0;
    sub_8006591C(owner);
    return 1;
}
