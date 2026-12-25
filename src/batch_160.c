#include "batch.h"

void multiplayer_options_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 id;
    FUNCTION_MARKER(0x80068C9C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mmultopt.rsc", 0);
    screen->back_requested = 0;
    item = shell_find_group(screen, "m_multopt_gametype");
    id = multiplayer_settings.game_type;
    image = shell_find_image(item, id);
    item->image = image;
    item = shell_find_group(screen, "m_multopt_level");
    id = multiplayer_settings.map;
    image = shell_find_image(item, id);
    item->image = image;
    item = shell_find_group(screen, "m_multopt_weapons");
    id = multiplayer_settings.weapons;
    image = shell_find_image(item, id);
    item->image = image;
    multiplayer_refresh_maps(screen);
}

void multiplayer_refresh_maps(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 index = 0, available, disabled;
    FUNCTION_MARKER(0x80069084, "SHELL.BIN");
    item = shell_find_group(screen, "m_multopt_level");
    image = item->first_image;
    while (image) {
        available = player_progress.maps;
        disabled = (available & (1u << (index & 31))) == 0;
        image->disabled = disabled;
        image->hidden = disabled;
        image = image->next;
        ++index;
    }
    image = item->image;
    if (image->disabled == 1) {
        image = item->last_image;
        while (image) {
            if (!image->disabled) item->image = image;
            image = image->previous;
        }
    }
}

void multiplayer_options_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80069230, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void multiplayer_options_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80069254, "SHELL.BIN");
    multiplayer_options_leave(screen);
}

void multiplayer_options_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80069924, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
