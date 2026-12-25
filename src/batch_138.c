#include "batch.h"
#include <string.h>

static uint32 gallery_event_mission_available(uint32 selected)
{
    uint32 mission, available;
    if ((sint32)selected < 8)
    {
        if (selected == 6)
        {
            mission = missions[7].record;
            available = campaign[mission].stages[2].available;
            if (available) return available;
            return campaign[6].gallery;
        }
        mission = missions[selected].record;
        return campaign[mission].gallery;
    }
    if (selected == 8) return player_progress.awards & 0x800;
    return player_progress.awards & 0x100;
}

void gallery_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *node;
    uint32 selected, target, forward, attempts;
    char name[64];
    SCREEN_STATE *destination;
    FUNCTION_MARKER(0x8004E9D4, "SHELL.BIN");
    if (!screen_transition.complete) return;
    if (screen_transition.direction == 2)
    {
        screen->leave = 1;
        if (screen->back_requested)
        {
            destination = shell_find_screen("m_title");
            shell_screens.active = destination;
            return;
        }
        node = screen->selected;
        if (node->index != 1)
        {
            shell_screens.active = node->target;
            return;
        }
        selected = screen->gallery_selection;
        if ((sint32)selected < 8)
        {
            memset(name, 0, sizeof(name));
            selected = screen->gallery_selection;
            snprintf(name, sizeof(name), "m_movie_g%d", (sint32)(selected + 1u));
            destination = shell_find_screen(name);
            shell_screens.active = destination;
            return;
        }
        if (selected == 8)
        {
            movie_route.medals = 1;
            destination = shell_find_screen("m_movie_moh_medal");
        }
        else
        {
            movie_route.medals = 2;
            destination = shell_find_screen("m_movie_mov_medal");
        }
        shell_screens.active = destination;
        movie_route.from_gallery = 1;
        return;
    }
    if (event == 7)
    {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 8 || event == 9)
    {
        node = shell_find_group(screen, event == 8 ? "m_gallery_i_mission" : "m_gallery_i_history");
        screen->selected = node;
        return;
    }
    if (event == 10)
    {
        node = screen->selected;
        forward = node->index == 1;
        shell_move_selection(screen, forward);
        return;
    }
    if (event == 2)
    {
        node = screen->selected;
        target = node->index;
        if (!target) return;
        if (target == 2 && screen->gallery_selection - 7 < 3)
        {
            shell_play_sample(23);
            return;
        }
        shell_play_sample(26);
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
    {
        forward = event == 4;
        shell_move_selection(screen, forward);
        return;
    }
    if (event == 5 || event == 6)
    {
        for (attempts = 0; attempts < 10; ++attempts)
        {
            selected = screen->gallery_selection;
            if (event == 5)
            {
                ++selected;
                screen->gallery_selection = selected;
                if ((sint32)selected >= 10) screen->gallery_selection = 0;
            }
            else
            {
                --selected;
                screen->gallery_selection = selected;
                if ((sint32)selected < 0) screen->gallery_selection = 9;
            }
            shell_screens.slides.page = 1;
            selected = screen->gallery_selection;
            shell_screens.slides.mission = selected + 1;
            if (gallery_event_mission_available(selected)) return;
        }
    }
}
