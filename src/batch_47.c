#include "batch.h"
#include "xport_trace.h"

void sub_80054498(uint32 entry, uint32 group)
{
    uint32 descriptor, frame, offset, index = 0, source, indices, bank, destination, value;
    FUNCTION_MARKER(0x80054498, "LEVEL.BIN");
    descriptor = r_u32(entry); frame = r_u32(entry + 0xC);
    offset = frame * r_u16(descriptor + 0x12) * 10;
    while (index < r_u16(descriptor + 0x12))
    {
        indices = r_u32(entry + 4); source = r_u32(entry + 8) + offset;
        bank = r_u32(0x8009899C + (group << 8));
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
