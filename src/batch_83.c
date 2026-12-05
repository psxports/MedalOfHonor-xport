#include "batch.h"

void sub_8005F068(uint32 value)
{
    uint32 world, count, record, links, selected, selected_index, index;
    uint32 link, node, flags, created, current, type, linked_index;
    sint32 link_identifier, record_identifier;
    FUNCTION_MARKER(0x8005F068, "LEVEL.BIN");
    selected = 0;
    selected_index = 0xFFFFFFFF;
    world = r_u32(0x8009D648);
    world = r_u32(world + 0x388);
    count = r_u32(world + 12);
    record = r_u32(world + 8);
    links = r_u32(world + 20);
    if ((sint32)count > 0)
    {
        index = 0;
        do
        {
            if (r_u32(record + 4) == value)
            {
                selected = record;
                selected_index = index;
            }
            index++;
            record += 0x34;
        } while ((sint32)index < (sint32)count);
    }
    if (!selected) return;
    linked_index = r_u32(selected + 0x2C);
    link = links + (linked_index << 3);
    node = r_u32(link + 4);
    link_identifier = r_s16(node + 0x34);
    record_identifier = r_s16(selected + 4);
    if (link_identifier == record_identifier && (r_u32(link) & 2)) return;
    if (r_u32(0x80097FE0) != 0xFFFFFFFF)
    {
        current = r_u32(0x80097FE4);
        if (current)
        {
            current = r_u32(current + 0x388);
            w_u32(current + 4, 0x709);
        }
        return;
    }
    created = sub_8005EA54(0x2C, 0, 10, 0, 0x20000, 0, 0x8000, 0, selected_index);
    if (!created) return;
    w_u32(0x80097FE0, selected_index);
    level_sub_8006B834(created);
    current = r_u32(0x8009D64C);
    w_u32(0x80097FE4, created);
    while (current)
    {
        type = r_u32(current + 8);
        if (type == 0x1402)
        {
            flags = r_u32(current + 12);
            if (!(flags & 0x20080000))
            {
                flags = r_u32(current + 0x3C);
                w_u32(current + 0x3C, flags | 0x100);
            }
        }
        current = r_u32(current + 4);
    }
    linked_index = r_u32(selected + 0x2C);
    current = r_u32(0x8009D64C);
    link = links + (linked_index << 3);
    while (current)
    {
        if (r_u32(current + 0x1C) == link)
            sub_800662CC(0x2B, current, 0, 0);
        current = r_u32(current + 4);
    }
}
