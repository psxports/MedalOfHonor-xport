#include "batch.h"

/* original LEVEL.BIN, full Ghidra baseline and 247 MIPS instructions reviewed */
void level_sub_8007C71C(uint32 owner)
{
    uint32 display, ordering_table, packet, end, offset, state, pool;
    uint32 first, second, third, x, y, z, projected, index, tag, head;
    static const sint32 coordinates[4][4] = {
        {0, -12, 0, -5}, {0, 12, 0, 5},
        {-18, 0, -8, 0}, {18, 0, 8, 0}
    };

    FUNCTION_MARKER(0x8007C71Cu, "LEVEL.BIN");
    display = r_u32(0x8009C83Cu);
    ordering_table = r_u32(0x8009C838u);
    packet = sub_80053BD4(display, &end);
    end -= 16u;
    if (packet + 64u > end) return;

    offset = r_u32(0x8009D320u);
    state = r_u32(owner + 0x388u);
    pool = 0x8009D324u + offset;
    for (index = 0u; index < 8u; index += 2u) {
        first = xport_gte_read_control(index);
        second = xport_gte_read_control(index + 1u);
        w_u32(pool + index * 4u, first);
        w_u32(pool + index * 4u + 4u, second);
    }
    w_u32(0x8009D320u, offset + 32u);

    first = r_u32(0x8009C804u);
    second = r_u32(0x8009C808u);
    xport_gte_write_control(0u, first);
    xport_gte_write_control(1u, second);
    first = r_u32(0x8009C80Cu);
    second = r_u32(0x8009C810u);
    third = r_u32(0x8009C814u);
    xport_gte_write_control(2u, first);
    xport_gte_write_control(3u, second);
    xport_gte_write_control(4u, third);
    first = r_u32(0x8009C818u);
    second = r_u32(0x8009C81Cu);
    xport_gte_write_control(5u, first);
    third = r_u32(0x8009C820u);
    xport_gte_write_control(6u, second);
    xport_gte_write_control(7u, third);

    x = r_u16(state + 0x1A6u);
    y = r_u16(state + 0x1AAu);
    z = r_u16(state + 0x1AEu);
    xport_gte_write_data(0u, x | (y << 16));
    /* data register 1 consumes only z; original private padding is not an input */
    xport_gte_write_data(1u, z);
    xport_gte_execute(0x180001u);
    projected = xport_gte_read_data(14u);
    offset = r_u32(0x8009D320u) - 32u;
    x = projected & 0xFFFFu;
    y = projected >> 16;
    first = r_u16(state + 0x190u);
    w_u16(state + 0x194u, (uint16)(x - first));
    second = r_u16(state + 0x192u);
    pool = 0x8009D324u + offset;
    w_u32(0x8009D320u, offset);
    w_u16(state + 0x196u, (uint16)(y - second));
    for (index = 0u; index < 8u; index += 2u) {
        second = r_u32(pool + index * 4u + 4u);
        first = r_u32(pool + index * 4u);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1u, second);
    }

    for (index = 0u; index < 4u; ++index) {
        /* SDK 8001DB40 sets a LINE_F2, despite the Ghidra triangle annotation */
        setLineF2((LINE_F2 *)psx_addr(packet, 16u));
        w_u8(packet + 4u, 0x80u);
        w_u8(packet + 5u, 0x20u);
        w_u8(packet + 6u, 0x20u);
        w_u16(packet + 8u, (uint16)((sint32)x + coordinates[index][0]));
        w_u16(packet + 10u, (uint16)((sint32)y + coordinates[index][1]));
        if (index >= 2u) tag = r_u32(packet);
        w_u16(packet + 12u, (uint16)((sint32)x + coordinates[index][2]));
        if (index < 2u) tag = r_u32(packet);
        w_u16(packet + 14u, (uint16)((sint32)y + coordinates[index][3]));
        head = r_u32(ordering_table);
        w_u32(packet, (tag & 0xFF000000u) | (head & 0xFFFFFFu));
        head = r_u32(ordering_table);
        w_u32(ordering_table, (head & 0xFF000000u) | (packet & 0xFFFFFFu));
        packet += 16u;
    }
    sub_80053BF4(packet);
}
