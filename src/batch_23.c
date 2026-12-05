#include "batch.h"

void sub_800496D4(void)
{
    uint32 current, previous = 0, value;
    FUNCTION_MARKER(0x800496D4, "LEVEL.BIN");
    current = r_u32(0x80093B10);
    if (!current) return;
    value = r_u32(current);
    if (value)
    {
        do
        {
            do
            {
                previous = current;
                current = r_u32(current);
                value = r_u32(current);
            } while (value);
            sub_80036E44(current);
            if (previous) w_u32(previous, 0);
            current = r_u32(0x80093B10);
            value = r_u32(current);
            previous = current;
        } while (value);
    }
    current = r_u32(0x80093B10);
    sub_80036E44(current);
    w_u32(0x80093B10, 0);
}
