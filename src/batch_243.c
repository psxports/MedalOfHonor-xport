#include "batch.h"

static void hud_triangle_vertices(uint32 vertices, uint32 packed)
{
    uint32 first = vertices + ((packed & 0x3FF) << 3);
    uint32 second = vertices + ((packed >> 7) & 0x1FF8);
    uint32 third = vertices + ((packed >> 17) & 0x1FF8);
    uint32 value;
    value = r_u32(first); xport_gte_write_data(0, value);
    value = r_u32(first + 4); xport_gte_write_data(1, value);
    value = r_u32(second); xport_gte_write_data(2, value);
    value = r_u32(second + 4); xport_gte_write_data(3, value);
    value = r_u32(third); xport_gte_write_data(4, value);
    value = r_u32(third + 4); xport_gte_write_data(5, value);
}

static void hud_link_packet(uint32 packet, uint32 entry, uint32 tag)
{
    uint32 value = r_u32(entry);
    w_u32(packet, (tag & 0xFF000000) | (value & 0xFFFFFF));
    value = r_u32(entry);
    w_u32(entry, (value & 0xFF000000) | (packet & 0xFFFFFF));
}

void level2p_sub_800777C8(uint32 owner)
{
    static const uint32 controls[8] = { 0x800, 0, 0x400, 0, 0x1000, 0, 0, 201 };
    uint32 state, kind, model, ordering_table, faces, vertices, colors, remaining;
    uint32 packet, limit, cursor, packed, first, second, third, value, tag, index, left;

    FUNCTION_MARKER(0x800777C8, "LEVEL2P.BIN");
    state = r_u32(owner + 0x388);
    kind = r_u32(0x80098B88);
    model = r_u32(state + 0x704);
    ordering_table = r_u32(0x80098B84);
    faces = r_u32(model + 0x30);
    vertices = r_u32(model + 0x88);
    colors = r_u32(model + 0xC4);
    remaining = r_u32(faces);
    cursor = faces + 4;
    packet = sub_8005365C(kind, &limit);
    limit -= 28;
    if (limit < packet + remaining * 28) return;
    for (index = 0; index < 8; ++index) xport_gte_write_control(index, controls[index]);
    xport_gte_write_control(26, 400);
    packed = r_u32(faces + 4);
    hud_triangle_vertices(vertices, packed);
    while ((sint32)remaining > 0 && packet < limit)
    {
        xport_gte_execute(0x280030);
        packed = r_u32(cursor);
        cursor += 4;
        --remaining;
        first = r_u32(colors + ((packed & 0x3FF) << 2));
        second = r_u32(colors + ((packed >> 8) & 0xFFC));
        third = r_u32(colors + ((packed >> 18) & 0xFFC));
        value = xport_gte_read_data(12); w_u32(packet + 8, value);
        value = xport_gte_read_data(13); w_u32(packet + 16, value);
        value = xport_gte_read_data(14); w_u32(packet + 24, value);
        w_u8(packet + 3, 6);
        w_u32(packet + 4, first);
        w_u32(packet + 12, second);
        w_u32(packet + 20, third);
        w_u8(packet + 7, 0x30);
        tag = r_u32(packet);
        hud_link_packet(packet, ordering_table + 4, tag);
        packet += 28;
        if ((sint32)remaining <= 0) break;
        packed = r_u32(cursor);
        hud_triangle_vertices(vertices, packed);
    }
    value = r_u32(0x80096974);
    xport_gte_write_control(26, value);
    left = 0;
    for (index = 0; index < 2; ++index)
    {
        w_u8(packet + 3, 5);
        w_u8(packet + 7, 0x28);
        w_u8(packet + 4, 12);
        w_u8(packet + 5, 4);
        w_u8(packet + 6, 0);
        w_u16(packet + 8, left); w_u16(packet + 10, 0);
        w_u16(packet + 12, left + 128); w_u16(packet + 14, 0);
        w_u16(packet + 16, left); w_u16(packet + 18, 120);
        w_u16(packet + 20, left + 128); w_u16(packet + 22, 120);
        left += 384;
        tag = r_u32(packet);
        hud_link_packet(packet, ordering_table + 4, tag);
        packet += 24;
    }
    w_u16(packet + 8, 256);
    w_u16(packet + 12, 256);
    w_u8(packet + 3, 3);
    tag = r_u32(packet);
    w_u8(packet + 7, 0x40);
    w_u8(packet + 4, 128); w_u8(packet + 5, 128); w_u8(packet + 6, 128);
    w_u16(packet + 10, 0);
    w_u16(packet + 14, 120);
    hud_link_packet(packet, ordering_table + 4, tag);
    packet += 16;
    w_u16(packet + 8, 128);
    w_u8(packet + 4, 128); w_u8(packet + 5, 128); w_u8(packet + 6, 128);
    w_u8(packet + 3, 3); w_u8(packet + 7, 0x40);
    w_u16(packet + 10, 60); w_u16(packet + 12, 384); w_u16(packet + 14, 60);
    tag = r_u32(packet);
    hud_link_packet(packet, ordering_table + 4, tag);
    sub_8005367C(packet + 16);
}

void level2p_sub_80077D70(uint32 owner, uint32 render)
{
    uint32 primary, state, saved[8], block, index, first, second, third, fourth;
    uint32 flags, bone, ordering_table, kind;

    FUNCTION_MARKER(0x80077D70, "LEVEL2P.BIN");
    primary = r_u32(0x8009942C);
    state = r_u32(owner + 0x388);
    if (owner == primary)
    {
        if (r_u32(state + 0x678) == 400 && !(r_u32(state) & 0x8000))
        {
            sub_80065698(owner, render);
            level2p_sub_80068F0C(state + 0x850, render);
        }
        if (r_u32(state) & 0x100) level2p_sub_800777C8(owner);
        else
        {
            index = r_u8(state + 0x55) * 68;
            first = r_s16(0x8008F92C + index);
            second = r_s16(0x8008F92E + index);
            level2p_sub_8007966C(owner, first, second);
        }
        return;
    }
    for (index = 0; index < 8; ++index) saved[index] = r_u32(owner + 0x340 + index * 4);
    for (block = 0; block < 32; block += 16)
    {
        first = r_u32(state + 0x154 + block);
        second = r_u32(state + 0x158 + block);
        third = r_u32(state + 0x15C + block);
        fourth = r_u32(state + 0x160 + block);
        w_u32(owner + 0x340 + block, first);
        w_u32(owner + 0x344 + block, second);
        w_u32(owner + 0x348 + block, third);
        w_u32(owner + 0x34C + block, fourth);
    }
    flags = r_u16(state + 0x14E);
    w_u16(state + 0x14E, flags | 0x8000);
    flags = r_u32(state + 0xA8);
    w_u32(state + 0xA8, flags & 0xFFFFFFDF);
    sub_80065698(owner, render);
    bone = r_u32(state + 0x1FC);
    sub_80051840(owner, state + 0xA4, state + 0x1F4, bone);
    level2p_sub_80068694(state + 0x1F4, render);
    ordering_table = r_u32(render + 0x2218);
    kind = r_u32(render + 0x221C);
    sub_800802E8(state + 0xA4, ordering_table, kind);
    for (index = 0; index < 8; ++index) w_u32(owner + 0x340 + index * 4, saved[index]);
}
