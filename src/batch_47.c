#include "batch.h"
#include "xport_trace.h"

void level_apply_face_frame(const TSP_ANIMATION *entry, uint32 group)
{
    uint32 offset, index = 0, source, indices, bank, destination, value;
    FUNCTION_MARKER(0x80054498, "LEVEL.BIN");
    offset = entry->frame * entry->face_count * 10u;
    while (index < entry->face_count)
    {
        bank = r_u32(0x8009899C + (group << 8));
        indices = bank + entry->indices_offset;
        source = bank + entry->frames_offset + offset;
        value = r_u16(indices + (index << 1));
        destination = bank + r_u32(bank + 0x10) + (value << 4);
        w_u16(destination + 6, r_u16(source));
        w_u16(destination + 0xA, r_u16(source + 4));
        w_u16(destination + 0xE, r_u16(source + 8));
        w_u16(destination + 0xC, r_u16(source + 6));
        ++index; value = r_u16(source + 2); offset += 10;
        w_u16(destination + 8, value);
    }
}
