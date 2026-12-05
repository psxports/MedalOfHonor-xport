#include "batch.h"

void sub_80046C50(uint32 camera, uint32 first, uint32 second)
{
    uint32 data;
    FUNCTION_MARKER(0x80046C50, "LEVEL.BIN");
    data = r_u32(camera + 0x388);
    w_u16(data + 0xCC, first);
    w_u16(data + 0xCE, second);
}
