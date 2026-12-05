#include "batch.h"

void sub_8004FDA8(uint32 owner, uint32 view)
{
    uint32 data, index, packet, head, packet_tag, head_tag, stage, stride, offset;
    FUNCTION_MARKER(0x8004FDA8, "LEVEL.BIN");
    data = r_u32(owner + 0x388);
    if (r_u32(data + 4)) return;
    for (stage = 0; stage < 2; ++stage) {
        stride = stage ? 8 : 0x18;
        offset = stage ? 0x1C : 0x2C;
        index = r_u32(view + 0x221C);
        packet = data + index * stride + offset;
        head = r_u32(view + 0x2218);
        packet_tag = r_u32(packet);
        head_tag = r_u32(head);
        w_u32(packet, (packet_tag & 0xFF000000) | (head_tag & 0xFFFFFF));
        index = r_u32(view + 0x221C);
        head = r_u32(view + 0x2218);
        packet = data + index * stride + offset;
        head_tag = r_u32(head);
        w_u32(head, (head_tag & 0xFF000000) | (packet & 0xFFFFFF));
    }
}
