#include "batch.h"
#include "xport_trace.h"

/* complete LEVEL MIPS and Ghidra: 80052F14 (304 words), 800533D4 (28 words) */
void sub_80052F14(uint32 owner, uint32 instance, uint32 command)
{
    uint32 position, axis, count, variation, random, result, x, y, z;
    FUNCTION_MARKER(0x80052F14, "LEVEL.BIN");
    if (owner) position = owner + 0x20C;
    else
    {
        position = 0x800AB920;
        for (axis = 0; axis < 3; ++axis)
            w_u32(position + axis * 4,
                (uint32)r_s16(r_u32(instance + 4) + 0x10 + axis * 2) << 16);
    }
    switch (command)
    {
    case 0:
    case 5:
        sub_800719C0(owner, 4, 4, 60, 0x10000, 0x1000, 0x40000, 7, r_u32(instance + 4));
        random = sub_8001552C();
        count = (random * 5 >> 15) + 15;
        level_sub_80073BA8(position, 5, count, 40, 25, 80, 30, 0x3FF, 0x3F,
            0x3E0, 255, 1, 0x17FFF, 0, 0);
        if (!command) sub_80042DF8(owner);
        break;
    case 1:
    case 6:
        random = sub_8001552C();
        count = (random * 3 >> 15) + 2;
        random = sub_8001552C();
        variation = (random * 4 >> 15) + 6;
        level_sub_80073BA8(position, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0,
            0x3E0, 254, 15, 0x10000, 1, variation);
        if (command == 1)
        {
            random = sub_8001552C();
            if ((random * 100 >> 15) < 50)
            {
                random = sub_8001552C();
                variation = random % 4;
                level_sub_80041CE8(0, variation, owner, 0xCCCC, 0, 0x8000, 0x2000, 0, 0, 0, 0);
            }
        }
        break;
    case 2:
        result = sub_80074A60();
        x = r_u32(position);
        y = r_u32(position + 4);
        z = r_u32(position + 8);
        w_u32(result + 0x20C, x);
        w_u32(result + 0x210, y);
        w_u32(result + 0x214, z);
        level_sub_8006B834(result);
        break;
    case 3:
        random = sub_8001552C();
        count = (random * 5 >> 15) + 15;
        level_sub_80073BA8(position, 5, count, 40, 25, 15, 100, 0x3F4, 0xE0,
            0x3E0, 254, 15, 0x17FFF, 0, 0);
        break;
    case 4:
        result = sub_800719C0(owner, 18, 30, 800, 0x40000, 0x5000, 0x140000, 3, r_u32(instance + 4));
        if (result) w_u32(result + 0x14, 0x88004450);
        sub_80042DF8(owner);
        sub_8004FE84(1, 1, 2, 2, 192, 192, 192, 128, 128, 128);
        break;
    case 7:
    case 8:
        sub_800719C0(owner, 6, 10, 15, 0x3000, 0x200, 0x20000, 5, r_u32(instance + 4));
        random = sub_8001552C();
        count = (random * 3 >> 15) + 2;
        random = sub_8001552C();
        variation = (random * 4 >> 15) + 6;
        level_sub_80073BA8(position, 1, count, 30, 25, 15, 100, 0x3F4, 0xE0,
            0x3E0, 254, 15, 0x10000, 1, variation);
        if (command == 7) sub_80042DF8(owner);
        break;
    }
}

uint32 sub_800533D4(uint32 owner, uint32 unused, uint32 command, uint32 bank, uint32 sample,
    uint32 pitch, uint32 pitch_random, uint32 volume, uint32 volume_random)
{
    FUNCTION_MARKER(0x800533D4, "LEVEL.BIN");

    if (bank) --bank;
    return level_sub_80041CE8((sint16)bank, sample, owner, volume, volume_random,
        pitch, pitch_random, 0, command == 3, 0, 0);
}
