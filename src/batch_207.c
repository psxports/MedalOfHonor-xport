#include "batch.h"

/* original LEVEL2P.BIN, full Ghidra baseline and 247 MIPS instructions reviewed */
void level2p_sub_80079290(uint32 owner)
{
    uint32 display, ordering_table, packet, end, offset, state, pool;
    uint32 first, second, third, x, y, z, projected, index, tag, head;
    static const sint32 coordinates[4][4] = {
        {0, -12, 0, -5}, {0, 12, 0, 5},
        {-18, 0, -8, 0}, {18, 0, 8, 0}
    };

    FUNCTION_MARKER(0x80079290u, "LEVEL2P.BIN");
    display = r_u32(0x80098B88u);
    ordering_table = r_u32(0x80098B84u);
    packet = sub_8005365C(display, &end);
    end -= 16u;
    if (packet + 64u > end) return;

    offset = r_u32(0x80099100u);
    state = r_u32(owner + 0x388u);
    pool = 0x80099104u + offset;
    for (index = 0u; index < 8u; index += 2u) {
        first = xport_gte_read_control(index);
        second = xport_gte_read_control(index + 1u);
        w_u32(pool + index * 4u, first);
        w_u32(pool + index * 4u + 4u, second);
    }
    w_u32(0x80099100u, offset + 32u);

    first = r_u32(0x80098B50u);
    second = r_u32(0x80098B54u);
    xport_gte_write_control(0u, first);
    xport_gte_write_control(1u, second);
    first = r_u32(0x80098B58u);
    second = r_u32(0x80098B5Cu);
    third = r_u32(0x80098B60u);
    xport_gte_write_control(2u, first);
    xport_gte_write_control(3u, second);
    xport_gte_write_control(4u, third);
    first = r_u32(0x80098B64u);
    second = r_u32(0x80098B68u);
    xport_gte_write_control(5u, first);
    third = r_u32(0x80098B6Cu);
    xport_gte_write_control(6u, second);
    xport_gte_write_control(7u, third);

    x = r_u16(state + 0x822u);
    y = r_u16(state + 0x826u);
    z = r_u16(state + 0x82Au);
    xport_gte_write_data(0u, x | (y << 16));
    /* data register 1 ignores the original private padding above z */
    xport_gte_write_data(1u, z);
    xport_gte_execute(0x180001u);
    projected = xport_gte_read_data(14u);
    offset = r_u32(0x80099100u) - 32u;
    x = projected & 0xFFFFu;
    y = projected >> 16;
    first = r_u16(state + 0x80Cu);
    w_u16(state + 0x810u, (uint16)(x - first));
    second = r_u16(state + 0x80Eu);
    pool = 0x80099104u + offset;
    w_u32(0x80099100u, offset);
    w_u16(state + 0x812u, (uint16)(y - second));
    for (index = 0u; index < 8u; index += 2u) {
        second = r_u32(pool + index * 4u + 4u);
        first = r_u32(pool + index * 4u);
        xport_gte_write_control(index, first);
        xport_gte_write_control(index + 1u, second);
    }

    for (index = 0u; index < 4u; ++index) {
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
    sub_8005367C(packet);
}
