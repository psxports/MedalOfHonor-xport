#include "batch.h"
#include "xport_trace.h"

/* complete LEVEL MIPS and Ghidra: 80053444 (8), 80053464 (46), 8005351C (32 words) */
void sub_80053444(uint32 channel)
{
    FUNCTION_MARKER(0x80053444, "LEVEL.BIN");
    level_sub_800425C4(channel);
}

void sub_80053464(uint32 unused_instance, uint32 unused_owner, uint32 text_id)
{
    uint32 y, text;
    FUNCTION_MARKER(0x80053464, "LEVEL.BIN");
    (void)unused_instance; (void)unused_owner;
    if (r_s32(0x80099ED0) >= 50) return;
    if (text_id != r_u32(0x8009862C))
    {
        y = r_u32(0x80098628);
        w_u32(0x8009862C, text_id);
        y += 12;
        w_u32(0x80098628, y);
        if ((sint32)y > 156) w_u32(0x80098628, 120);
    }
    text = r_u32(0x80098188 + (text_id << 2));
    y = r_u32(0x80098628);
    sub_8005F28C(text, 20, y, 128, 128, 128, 1, 100, 255, 3, 0);
}

uint32 sub_8005351C(uint32 owner, uint32 instance, uint32 category)
{
    uint32 list, end, value;
    FUNCTION_MARKER(0x8005351C, "LEVEL.BIN");
    if (owner) instance = r_u32(owner + 0x1C);
    if (!instance) return 0;
    list = r_u32(r_u32(instance + 4) + 0x48);
    if (!list) return 0;
    end = list + 4 + (r_u32(list) << 2);
    list += 4;
    while (list < end)
    {
        value = r_u8(list);
        list += 4;
        if (value == category) return 1;
    }
    return 0;
}
