#include "batch.h"

void sub_80071DE4(uint32 screen)
{
    uint32 data, frame_offset, row, row_offset, flag_offset, column, packet_offset;
    uint32 work, packet, renderer, ordering, packet_header, ordering_header, link;
    uint8 frame, active;
    FUNCTION_MARKER(0x80071DE4, "SHELL.BIN");
    frame = r_u8(0x8007BF90);
    data = r_u32(screen + 0x50);
    frame_offset = frame * 0xC30;
    for (row = 0; row < 13; ++row) {
        flag_offset = row * 7;
        row_offset = row * 0xF0;
        work = r_u32(data);
        active = r_u8(work + 0x1860 + flag_offset);
        if (!active) continue;
        column = 0;
        packet_offset = 0;
        do {
            packet = work + frame_offset + row_offset + packet_offset;
            renderer = r_u32(0x8007BF4C);
            ordering = r_u32(renderer + 0x74);
            packet_header = r_u32(packet);
            ordering_header = r_u32(ordering + 0xFF0);
            w_u32(packet, (packet_header & 0xFF000000) | (ordering_header & 0x00FFFFFF));
            renderer = r_u32(0x8007BF4C);
            ordering = r_u32(renderer + 0x74);
            link = r_u32(data);
            ++column;
            link += frame_offset + row_offset + packet_offset;
            ordering_header = r_u32(ordering + 0xFF0);
            w_u32(ordering + 0xFF0, (ordering_header & 0xFF000000) | (link & 0x00FFFFFF));
            work = r_u32(data);
            active = r_u8(work + 0x1860 + flag_offset + column);
            packet_offset += 0x28;
        } while (active);
    }
}
