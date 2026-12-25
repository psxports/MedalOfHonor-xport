#include "game_level_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"

uint32 sub_8008B3D4(void)
{
    FUNCTION_MARKER(0x8008B3D4u, "LEVEL.BIN");
    return 1u;
}

void level_sub_8006B894(void)
{
    FUNCTION_MARKER(0x8006B894u, "LEVEL.BIN");
}

uint32 level_sub_80064374(void)
{
    PSX_RECT rectangle;
    uint32 index, width, height;
    uint8 red, green, blue;
    FUNCTION_MARKER(0x80064374, "LEVEL.BIN");
    if (player_progress.active_cheats & 8) w_u32(0x800AA174, 1);
    draft_missing_call(0x80015B28, 0x8003C5E8, 20);
    draft_missing_call(0x8001D1D8);
    draft_missing_call(0x8001CA78);
    for (index = 0; index < 4; ++index) {
        draft_missing_call(0x8001AB2C, 0xF2000000 | index);
    }
    level_sub_8004A634();
    sub_80061598();
    level_sub_8004943C();
    red = loading_colors.to_level[0];
    green = loading_colors.to_level[1];
    blue = loading_colors.to_level[2];
    rectangle.x = 142;
    rectangle.y = 207;
    rectangle.w = 60;
    rectangle.h = 6;
    ClearImage(&rectangle, red, green, blue);
    /* sdk adapter TODO: register the guest callback */
    draft_missing_call(0x8001CB08, 0x80090D38);
    while (!(r_u32(0x8009C840) & 32)) {
        width = r_u32(0x8009A5C8);
        height = r_u32(0x8009A5CC);
        sub_800502B4(0x8009A620, width, height, 400);
        w_u32(0x8009A618, (player_progress.active_cheats & 2) != 0);
        sub_800640B4();
    }
    draft_missing_call(0x8001CB08, 0);
    return 0;
}

void level_sub_80087078(void)
{
    FUNCTION_MARKER(0x80087078u, "LEVEL.BIN");
}
