#include "batch.h"

void sub_8008CE00(uint32 allocation, uint32 mode)
{
    FUNCTION_MARKER(0x8008CE00, "LEVEL.BIN");
    if (mode & 1) sub_8001DFB0(allocation);
}

void sub_8008D050(uint32 allocation, uint32 mode)
{
    uint32 begin, cursor;
    FUNCTION_MARKER(0x8008D050, "LEVEL.BIN");
    begin = allocation + 0x44;
    cursor = allocation + 0xEC;
    if (begin && begin != cursor) {
        cursor -= 0x1C;
        do {
            sub_8008CE00(cursor, 2);
            if (cursor == begin) break;
            cursor -= 0x1C;
        } while (1);
    }
    if (mode & 1) sub_8001DFB0(allocation);
}
