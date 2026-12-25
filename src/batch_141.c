#include "batch.h"

void mission_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *node;
    SHELL_IMAGE *image;
    uint32 mission, level, value, forward;
    char name[64];
    SCREEN_STATE *destination;
    FUNCTION_MARKER(0x8004FF60, "SHELL.BIN");
    if (!screen_transition.complete) return;
    if (screen_transition.direction == 2)
    {
        screen->leave = 1;
        if (!mission_menu.launch)
        {
            node = screen->selected;
            shell_screens.active = node->target;
            return;
        }
        if (!mission_menu.stage)
        {
            value = mission_menu.mission;
            snprintf(name, sizeof(name), "m_movie_b%d", (sint32)(value + 1u));
            destination = shell_find_screen(name);
            shell_screens.active = destination;
            movie_route.return_to_title = 0;
        }
        else
        {
            destination = shell_find_screen("m_brief");
            shell_screens.active = destination;
        }
        mission = mission_menu.mission;
        player_progress.mission = mission;
        if (mission == 6) player_progress.mission = 7;
        mission = player_progress.mission;
        level = mission_menu.stage;
        missions[mission].stage = level;
        shell_prepare_level(1);
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 5)
    {
        node = shell_find_group(screen, "m_mission_mission_boxes");
        image = node->image;
        value = image->index;
        mission_menu.mission = value;
        node = shell_find_group(screen, "m_mission_level_boxes");
        image = node->image;
        mission_menu.launch = 1;
        value = image->index;
        mission_menu.stage = value;
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4)
    {
        node = screen->selected;
        if (node)
        {
            forward = event == 4;
            shell_cycle_image(node, forward, NULL);
        }
        return;
    }
    if (event == 6)
        mission_menu_set_page(screen, (uint32)1, (uint32)0);
    if (event == 7)
    {
        node = screen->selected;
        image = node->image;
        value = image->index;
        mission_menu_set_page(screen, (uint32)2, value + 1);
    }
}
