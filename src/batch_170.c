#include "batch.h"

void developer_enter(SCREEN_STATE *screen)
{
    uint32 mode;
    FUNCTION_MARKER(0x8006FCC4, "SHELL.BIN");
    developer_menu.category = 0;
    developer_menu.stage = 0;
    developer_menu.choosing_stage = 0;
    developer_hide_images(screen);
    mode = developer_menu.choosing_stage;
    developer_set_page(screen, mode, 0);
    shell_load_screen_resource(screen, "data\\scr2\\mdev.rsc", 0);
    developer_menu.return_to_title = 0;
}

void developer_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006FD3C, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void developer_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006FD60, "SHELL.BIN");
    developer_leave(screen);
}

void developer_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *selected;
    uint32 id;
    SCREEN_STATE *destination;
    FUNCTION_MARKER(0x8006FD90, "SHELL.BIN");
    if (!screen_transition.complete) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (!developer_menu.return_to_title) {
            shell_screens.exit_requested = 1;
        } else {
            destination = shell_find_screen("m_title");
            shell_screens.active = destination;
        }
        return;
    }
    if (event == 2 || event == 5 || event == 6) {
        if (event == 6) developer_menu.return_to_title = 1;
        shell_fade_out();
        return;
    }
    if (event == 3) shell_move_selection(screen, 0);
    if (event == 4) shell_move_selection(screen, 1);
    if (developer_menu.choosing_stage == 1) {
        selected = screen->selected;
        id = selected->index;
        developer_menu.stage = id - 8;
    }
}

void developer_hide_images(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8007006C, "SHELL.BIN");
    group = screen->layers[0];
    image = shell_find_image(group, 3);
    while (image) {
        image->hidden = 1;
        image = image->next;
    }
}

void developer_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80070620, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
