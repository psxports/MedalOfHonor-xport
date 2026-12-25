#include "batch.h"

void level_publish_result(void)
{
    uint32 player, state, count, index, row;
    uint32 reserve, loaded, weapon, value, total, complete, comparison;
    FUNCTION_MARKER(0x8006210C, "LEVEL.BIN");
    player = r_u32(0x8009D654);
    count = r_u32(0x8009E874);
    state = r_u32(player + 0x388);
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        reserve = r_u16(state + index * 2 + 0x56);
        loaded = r_u16(state + index * 2 + 0x66);
        weapon = r_u8(0x8009E878 + index);
        w_u16(0x80093646 + weapon * 68, reserve + loaded);
    }
    row = 0x80093640;
    for (index = 0; index < 13; ++index)
    {
        value = r_u16(row + 6);
        mission_result.weapons[index].ammo = (uint16)value;
        value = r_u16(row + 0x30);
        row += 68;
        mission_result.weapons[index].count = (uint16)value;
    }
    count = r_u32(0x80098620);
    mission_result.completed = 0;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        if (r_u32(0x800988DC + index * 4))
        {
            value = mission_result.completed;
            mission_result.completed = (uint8)(value + 1u);
        }
    }
    total = r_u8(0x80098620);
    complete = mission_result.completed;
    comparison = r_u32(0x80098620);
    mission_result.objectives = (uint8)total;
    if (complete == comparison && !r_u32(0x80098624))
    {
        printf("Screwed by bloody designers! g_bPrimaryObjectivesComplete not set to TRUE when all objectives are complete");
        w_u32(0x80098624, 1);
    }
    value = r_u32(0x80098624);
    player = r_u32(0x8009D654);
    mission_result.success = value;
    value = r_u32(player + 0xF4);
    mission_result.health = value;
}

void level_exit(uint32 mode)
{
    FUNCTION_MARKER(0x80062298, "LEVEL.BIN");
    w_u8(0x800939FC, mode);
    mode &= 0xFF;
    switch (mode)
    {
        case 1:
            shell_session.flow = 3;
            level_publish_result();
            break;
        case 2:
            shell_session.flow = 1;
            break;
        case 3:
            shell_session.flow = 2;
            break;
        case 4:
            shell_session.flow = 0;
            level_publish_result();
            break;
    }
    level_stop_music();
    level_sub_80086B20(mode);
    sub_80061600();
}
