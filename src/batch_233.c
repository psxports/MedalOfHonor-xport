#include "batch.h"

void level2p_sub_8006C7EC(uint32 owner)
{
    uint32 state, group, timer, player, owner_x, player_x, player_z, owner_z;
    uint32 scale, handle, target, intensity, object, value, flags, counter;
    uint32 radius, red, green, blue;
    sint32 dx, dz, distance, radius_signed;
    const uint8 start_color[3] = { 0x40, 0x40, 0x40 };
    const uint8 end_color[3] = { 0x20, 0x20, 0x20 };

    FUNCTION_MARKER(0x8006C7EC, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    group = state + 0xC;
    timer = r_u32(group + 8);
    if (timer)
    {
        --timer;
        w_u32(group + 8, timer);
        if ((sint32)timer <= 0)
        {
            player = r_u32(0x8009943C);
            owner_x = r_u32(owner + 0x20C);
            player_x = r_u32(player + 0x20C);
            dx = (sint32)(player_x - owner_x) >> 16;
            player_z = r_u32(player + 0x214);
            owner_z = r_u32(owner + 0x214);
            dz = (sint32)(player_z - owner_z) >> 16;
            scale = level2p_sub_8005A3E4(0, owner);
            /* TODO: bind the borrowed native RGB adapter during integration */
            particle_burst_native_colors(owner + 0x20C, owner + 0x364,
                scale, 5, 3, 2, start_color, end_color);
            w_u32(group + 8, 0);

            if (dx < 0) dx = -dx;
            if (dz < 0) dz = -dz;
            distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
            if (distance < 3000)
            {
                player = r_u32(0x8009943C);
                value = r_u32(player + 0x388);
                handle = r_u32(value + 0xA0);
                target = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
                intensity = (3000 - distance) >> 4;
                level2p_sub_80046E98(target, intensity, 10);
                sub_8004E5D4(0, 0, intensity, 10, 1);
            }
            player = r_u32(0x80099440);
            if (player)
            {
                player_x = r_u32(player + 0x20C);
                owner_x = r_u32(owner + 0x20C);
                dx = (sint32)(player_x - owner_x) >> 16;
                player_z = r_u32(player + 0x214);
                owner_z = r_u32(owner + 0x214);
                dz = (sint32)(player_z - owner_z) >> 16;
                if (dx < 0) dx = -dx;
                if (dz < 0) dz = -dz;
                distance = dx >= dz ? dx + (dz >> 2) : dz + (dx >> 2);
                if (distance < 3000)
                {
                    value = r_u32(player + 0x388);
                    handle = r_u32(value + 0xA0);
                    target = handle ? r_u32(0x80099460 + ((handle & 0xFFFF) << 2)) : 0;
                    intensity = (3000 - distance) >> 4;
                    level2p_sub_80046E98(target, intensity, 10);
                    sub_8004E5D4(1, 0, intensity, 10, 1);
                }
            }
        }
    }

    object = r_u32(owner + 0x304);
    value = r_u32(object + 0x10);
    if ((sint32)value > 0)
    {
        value += 0xFFEF6AAB;
        if ((sint32)value <= 0x8000) value = 0x8000;
        w_u32(object + 0x10, value);
    }
    if (r_u32(group) != 2)
    {
        level2p_sub_8006C4B8(owner, group);
        if (r_u32(group) == 2)
        {
            w_u32(state, 1);
            object = r_u32(owner + 0x304);
            w_u32(object + 0x10, 0);
            flags = r_u32(owner + 0x10);
            w_u16(owner + 0x2E8, 0);
            w_u16(owner + 0x36, 0);
            w_u32(owner + 0x10, flags & 0xFFFFFFFD);
        }
    }
    group = state + 0x38;
    if (r_u32(group) == 2) w_u32(state + 4, 1);
    else level2p_sub_8006C4B8(owner, group);
    if (r_u32(state + 4) && r_u32(state)) level2p_sub_80066C64(owner);

    if (r_u32(0x80099438) != owner) return;
    counter = r_u8(0x8009A060);
    if (counter < 8)
    {
        radius = r_u16(0x800A94D0) + 175;
        radius_signed = (sint16)radius;
        red = r_u8(0x800A94CC);
        w_u8(0x8009A060, counter + 1);
        w_u8(0x800A94CC, red + 8);
        green = r_u8(0x800A94CD);
        blue = r_u8(0x800A94CE);
        w_u16(0x800A94D0, radius);
        w_u8(0x800A94CD, green + 3);
        w_u8(0x800A94CE, blue + 1);
        w_u32(0x800A94D4, radius_signed * radius_signed);
    }
    else
    {
        red = r_u8(0x800A94CC);
        w_u8(0x800A94CC, red - 4);
        green = r_u8(0x800A94CD);
        blue = r_u8(0x800A94CE);
        w_u8(0x800A94CD, green - 3);
        if (blue) w_u8(0x800A94CE, blue - 1);
        radius = r_u16(0x800A94D0) - 75;
        radius_signed = (sint16)radius;
        w_u16(0x800A94D0, radius);
        w_u32(0x800A94D4, radius_signed * radius_signed);
        if (r_u32(state))
        {
            w_u32(0x80099438, 0);
            w_u8(0x8009A060, 0);
        }
    }
}
