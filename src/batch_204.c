#include "batch.h"

uint32 level_sub_8007B534(uint32 owner)
{
    uint32 state;
    uint32 model;
    uint32 faces;
    uint32 vertices;
    uint32 colors;
    uint32 count;
    uint32 display;
    uint32 ordering_table;
    uint32 packet;
    uint32 cursor;
    uint32 packed;
    uint32 index;
    uint32 offset;
    uint32 first_color;
    uint32 second_color;
    uint32 third_color;
    uint32 tag;
    uint32 head;
    uint32 address;
    uint32 depth;

    FUNCTION_MARKER(0x8007B534, "LEVEL.BIN");
    state = r_u32(owner + 0x388);
    model = r_u32(state + 0x130);
    faces = r_u32(model + 0x30);
    vertices = r_u32(model + 0x88);
    colors = r_u32(model + 0xC4);
    cursor = faces + 4;
    count = r_u32(faces);
    display = r_u32(0x8009C83C);
    ordering_table = r_u32(0x8009C838);
    packet = display != 0 ? 0x80038190 : 0x80037D90;
    xport_gte_write_control(0, 0x1000);
    xport_gte_write_control(1, 0);
    xport_gte_write_control(2, 0x780);
    xport_gte_write_control(3, 0);
    xport_gte_write_control(4, 0x1000);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0xC9);
    xport_gte_write_control(26, 400);
    do {
        packed = r_u32(cursor);
        for (index = 0; index < 3; ++index) {
            if (index == 0)
                offset = (packed & 0x3FF) * 8;
            else if (index == 1)
                offset = (packed >> 7) & 0x1FF8;
            else
                offset = (packed >> 17) & 0x1FF8;
            xport_gte_write_data(index * 2, r_u32(vertices + offset));
            xport_gte_write_data(index * 2 + 1, r_u32(vertices + offset + 4));
        }
        if ((sint32)count <= 0)
            break;
        xport_gte_execute(0x280030);
        count -= 1;
        packed = r_u32(cursor);
        cursor += 4;
        first_color = r_u32(colors + (packed & 0x3FF) * 4);
        second_color = r_u32(colors + ((packed >> 8) & 0xFFC));
        third_color = r_u32(colors + ((packed >> 18) & 0xFFC));
        w_u32(packet + 8, xport_gte_read_data(12));
        w_u32(packet + 16, xport_gte_read_data(13));
        w_u32(packet + 24, xport_gte_read_data(14));
        w_u8(packet + 3, 6);
        w_u32(packet + 4, first_color);
        w_u32(packet + 12, second_color);
        w_u32(packet + 20, third_color);
        w_u8(packet + 7, 0x30);
        tag = r_u32(packet);
        head = r_u32(ordering_table + 4);
        w_u32(packet, (tag & 0xFF000000) | (head & 0x00FFFFFF));
        address = packet & 0x00FFFFFF;
        head = r_u32(ordering_table + 4);
        packet += 28;
        w_u32(ordering_table + 4, (head & 0xFF000000) | address);
    } while ((sint32)count > 0);
    depth = r_u32(0x8009A628);
    xport_gte_write_control(26, depth);
    return depth;
}

void level_sub_8007BA00(uint32 owner)
{
    FUNCTION_MARKER(0x8007BA00, "LEVEL.BIN");
    sub_8006A37C(owner);
}
