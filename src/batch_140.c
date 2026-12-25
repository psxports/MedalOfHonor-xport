#include "batch.h"

MISSION_MENU mission_menu;

void mission_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *node;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8004FDAC, "SHELL.BIN");
    mission_menu_set_page(screen, (uint32)1, (uint32)0);
    shell_load_screen_resource(screen, "data\\scr1\\mmission.rsc", 0);
    mission_menu.launch = 0;
    mission_menu.choosing_mission = 1;
    node = shell_find_group(screen, "m_mission_mission_boxes");
    image = node->image;
    if (image->disabled == 1)
        node->image = node->first_image;
}

void mission_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8004FF0C, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void mission_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8004FF30, "SHELL.BIN");
    mission_menu_leave(screen);
}
