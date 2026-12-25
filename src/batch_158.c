#include "batch.h"

void secret_menu_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80067A9C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\msecret.rsc", 0);
    screen->back_requested = 0;
    secret_menu_refresh_cheats(screen);
}

void secret_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80067AE4, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void secret_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80067B08, "SHELL.BIN");
    secret_menu_leave(screen);
}

void secret_menu_refresh_cheats(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 id, available, enabled, count;
    FUNCTION_MARKER(0x80067B38, "SHELL.BIN");
    item = screen->first_group;
    while (item) {
        id = item->index;
        available = player_progress.unlocked_cheats;
        if (available & (1u << (id & 31))) {
            id = item->index;
            item->hidden = 0;
            item->disabled = 0;
            enabled = player_progress.active_cheats;
            enabled = (enabled & (1u << (id & 31))) != 0;
            count = item->image_count - 1;
            image = 0;
            if ((enabled && (sint32)count > 0) ||
                (!enabled && (sint32)count >= 0)) {
                image = item->first_image;
                while (image) {
                    if (image->index == enabled) break;
                    image = image->next;
                }
            }
            item->image = image;
        } else {
            item->hidden = 1;
            item->disabled = 1;
        }
        item = item->next;
    }
    item = screen->last_group;
    while (item) {
        if (!item->disabled) screen->selected = item;
        item = item->previous;
    }
}

void secret_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800684C0, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
