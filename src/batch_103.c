#include "batch.h"

uint32 sub_800158AC(uint32 destination, uint32 value, sint32 bytes)
{
    uint32 cursor;
    FUNCTION_MARKER(0x800158AC, "SLUS_009.74");
    if (!destination || bytes <= 0) return 0;
    cursor = destination;
    do {
        w_u8(cursor, (uint8)value);
        --bytes;
        ++cursor;
    } while (bytes > 0);
    return destination;
}

void sub_8008EC4C(uint32 allocation)
{
    uint32 index, slot = 0x800C4378;
    FUNCTION_MARKER(0x8008EC4C, "LEVEL.BIN");
    for (index = 0; index < 5; ++index, slot += 0x1308) {
        if (allocation == slot) {
            sub_8008EC14(index);
            return;
        }
    }
}

void sub_8008ECA0(uint32 allocation, uint32 deferred)
{
    uint32 index, slot, count, limit;
    FUNCTION_MARKER(0x8008ECA0, "LEVEL.BIN");
    if (!deferred) {
        count = r_u32(0x800AB8D0) - 1;
        w_u32(0x800AB8D0, count);
        limit = r_u32(0x800AB8CC);
        w_u32(0x800AB8C8, (sint32)limit < (sint32)count ? count : limit);
        sub_8008EC4C(allocation);
        return;
    }
    slot = 0x800C4378;
    for (index = 0; index < 5; ++index, slot += 0x1308) {
        if (allocation == slot) {
            w_u32(slot + 0x1300, deferred);
            return;
        }
    }
}
