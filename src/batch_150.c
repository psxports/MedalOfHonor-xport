#include "batch.h"

/* shell war screen lifecycle and visibility, original mips and ghidra reviewed */
WAR_MENU war_menu;

void war_menu_show_confirmation(SCREEN_STATE *screen, uint8 visible, uint8 primary)
{
    SHELL_GROUP *group = screen->layers[0];
    SHELL_IMAGE *first = 0, *second, *third, *item;
    FUNCTION_MARKER(0x8005C454, "SHELL.BIN");
    if (group == 0) {
        group = screen->layers[0];
    } else if ((sint32)(group->image_count - 1) >= 3) {
        for (item = group->first_image; item != 0; item = item->next) {
            if (item->index == 3) {
                first = item;
                break;
            }
        }
        group = screen->layers[0];
    }
    second = shell_find_image(group, 4);
    third = shell_find_image(screen->layers[0], 5);
    if (visible == 0) {
        first->hidden = 1;
        second->hidden = 1;
        third->hidden = 1;
        return;
    }
    first->hidden = 0;
    if (primary != 0) {
        second->hidden = 0;
        third->hidden = 1;
    } else {
        second->hidden = 1;
        third->hidden = 0;
    }
}

void war_menu_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005C39C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr1\\mwar.rsc", 0);
    screen->back_requested = 0;
    war_menu.confirming = 0;
    war_menu.choice = 4;
    war_menu_show_confirmation(screen, 0, 1);
}

void war_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005C400, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void war_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005C424, "SHELL.BIN");
    war_menu_leave(screen);
}

void war_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8005CDA8, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
