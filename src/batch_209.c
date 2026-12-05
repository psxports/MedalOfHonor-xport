#include "batch.h"

/* original LEVEL2P.BIN, full Ghidra baseline and 277 MIPS instructions reviewed */
void level2p_sub_8007966C(uint32 object, uint32 first, uint32 second)
{
    uint32 buffer, ordering, limit, packet, state, mode, flags, x, y, index, current, header, tag;
    uint32 x0[4], y0[4], x1[4], y1[4];
    FUNCTION_MARKER(0x8007966Cu, "LEVEL2P.BIN");

    buffer = r_u32(0x80098B88u);
    ordering = r_u32(0x80098B84u);
    packet = sub_8005365C(buffer, &limit);
    limit -= 16u;
    if (packet + 64u > limit) return;
    state = r_u32(object + 0x388u);
    mode = r_u32(state + 0x844u);
    if (mode == 6u) return;
    flags = r_u32(state);
    if (!(flags & 0x20u)) return;
    if (!mode && !(flags & 0x1800000u)) {
        level2p_sub_80079290(object);
        return;
    }
    x = r_u16(state + 0x80Cu);
    if (!mode) x += r_u16(state + 0x810u);
    y = r_u16(state + 0x80Eu);
    if (!mode) y += r_u16(state + 0x812u);
    mode = r_u32(state + 0x844u);
    x0[0] = x; x1[0] = x;
    if (mode == 5u) {
        y0[0] = y - 8u; y1[0] = y + 6u;
        x0[1] = x - 24u; y0[1] = y - 18u; x1[1] = x + 24u; y1[1] = y - 18u;
        x0[2] = x - 32u; y0[2] = y - 12u; x1[2] = x - 8u; y1[2] = y + 16u;
        x0[3] = x + 32u; y0[3] = y - 12u; x1[3] = x + 8u; y1[3] = y + 16u;
    } else {
        y0[0] = y - 12u; y1[0] = y - 5u;
        x0[1] = x; y0[1] = y + 12u; x1[1] = x; y1[1] = y + 5u;
        x0[2] = x - 18u; y0[2] = y; x1[2] = x - 8u; y1[2] = y;
        x0[3] = x + 18u; y0[3] = y; x1[3] = x + 8u; y1[3] = y;
    }
    for (index = 0u; index < 4u; ++index) {
        current = packet + index * 16u;
        setLineF2((LINE_F2 *)psx_addr(current, 16u));
        if (!index) w_u16(current + 10u, (uint16)y0[index]);
        header = 0u;
        if (!index || mode != 5u) header = r_u32(current);
        if (index) {
            if (index == 1u && mode != 5u) w_u16(current + 10u, (uint16)y0[index]);
            else w_u16(current + 8u, (uint16)x0[index]);
        }
        w_u8(current + 4u, 0x80u);
        w_u8(current + 5u, 0x20u);
        w_u8(current + 6u, 0x20u);
        if (!index || (index == 1u && mode != 5u)) w_u16(current + 8u, (uint16)x0[index]);
        else w_u16(current + 10u, (uint16)y0[index]);
        w_u16(current + 12u, (uint16)x1[index]);
        w_u16(current + 14u, (uint16)y1[index]);
        if (index && mode == 5u) header = r_u32(current);
        tag = r_u32(ordering + 4u);
        w_u32(current, (header & 0xFF000000u) | (tag & 0xFFFFFFu));
        tag = r_u32(ordering + 4u);
        w_u32(ordering + 4u, (tag & 0xFF000000u) | (current & 0xFFFFFFu));
    }
    sub_8005367C(packet + 64u);
}
