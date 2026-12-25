#include "batch.h"

void gallery_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *node;
    uint32 selected, mission, valid = 0;
    sint32 index;
    FUNCTION_MARKER(0x8004E664, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr1\\mgal.rsc", 0);
    screen->back_requested = 0;
    node = shell_find_group(screen, "m_gallery_i_mission");
    screen->selected = node;
    selected = screen->gallery_selection;
    if (selected < 10)
    {
        if (selected == 9 && (player_progress.awards & 0x100))
            valid = 1;
        else if (selected == 8 && (player_progress.awards & 0x800))
            valid = 1;
        else
        {
            selected = screen->gallery_selection;
            if (selected == 6)
            {
                mission = missions[7].record;
                if (campaign[mission].stages[2].available || campaign[6].gallery)
                    valid = 1;
            }
            if (!valid)
            {
                selected = screen->gallery_selection;
                /* locked bonus items have no mission row */
                if (selected < 8u)
                {
                    mission = missions[selected].record;
                    if (campaign[mission].gallery) valid = 1;
                }
            }
        }
    }
    if (valid) return;
    screen->gallery_selection = (uint32)-1;
    if (player_progress.awards & 0x100) screen->gallery_selection = 9;
    if (player_progress.awards & 0x800) screen->gallery_selection = 8;
    for (index = 7; index >= 0; --index)
    {
        if (index == 6)
        {
            mission = missions[7].record;
            if (campaign[mission].stages[2].available || campaign[6].gallery)
                screen->gallery_selection = index;
        }
        else
        {
            mission = missions[index].record;
            if (campaign[mission].gallery)
                screen->gallery_selection = index;
        }
    }
}

void gallery_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8004E980, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void gallery_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8004E9A4, "SHELL.BIN");
    gallery_menu_leave(screen);
}
