#include "batch.h"

void sub_8006210C(void)
{
    uint32 player, state, count, index, row, output;
    uint32 reserve, loaded, weapon, value, total, complete, comparison;
    FUNCTION_MARKER(0x8006210C, "LEVEL.BIN");
    player = r_u32(0x8009D654);
    count = r_u32(0x8009E874);
    state = r_u32(player + 0x388);
    for (index = 0; (sint32)index < (sint32)count; ++index) {
        reserve = r_u16(state + index * 2 + 0x56);
        loaded = r_u16(state + index * 2 + 0x66);
        weapon = r_u8(0x8009E878 + index);
        w_u16(0x80093646 + weapon * 68, reserve + loaded);
    }
    row = 0x80093640;
    output = 0x80038D4C;
    for (index = 0; index < 13; ++index) {
        value = r_u16(row + 6);
        w_u16(output + 0x10, value);
        value = r_u16(row + 0x30);
        row += 68;
        w_u16(output + 0x12, value);
        output += 4;
    }
    count = r_u32(0x80098620);
    w_u8(0x80038D4D, 0);
    for (index = 0; (sint32)index < (sint32)count; ++index) {
        if (r_u32(0x800988DC + index * 4)) {
            value = r_u8(0x80038D4D);
            w_u8(0x80038D4D, value + 1);
        }
    }
    total = r_u8(0x80098620);
    complete = r_u8(0x80038D4D);
    comparison = r_u32(0x80098620);
    w_u8(0x80038D4C, total);
    if (complete == comparison && !r_u32(0x80098624)) {
        printf("Screwed by bloody designers! g_bPrimaryObjectivesComplete not set to TRUE when all objectives are complete");
        w_u32(0x80098624, 1);
    }
    value = r_u32(0x80098624);
    player = r_u32(0x8009D654);
    w_u32(0x80038D58, value);
    value = r_u32(player + 0xF4);
    w_u32(0x80038D54, value);
}

void sub_80062298(uint32 mode)
{
    FUNCTION_MARKER(0x80062298, "LEVEL.BIN");
    w_u8(0x800939FC, mode);
    mode &= 0xFF;
    switch (mode) {
    case 1:
        w_u32(0x80039C58, 3);
        sub_8006210C();
        break;
    case 2:
        w_u32(0x80039C58, 1);
        break;
    case 3:
        w_u32(0x80039C58, 2);
        break;
    case 4:
        w_u32(0x80039C58, 0);
        sub_8006210C();
        break;
    }
    level_sub_8008AB48();
    level_sub_80086B20(mode);
    sub_80061600();
}
