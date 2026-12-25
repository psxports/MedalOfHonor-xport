#include "batch.h"

uint32 postmission_input(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 active, id;
    FUNCTION_MARKER(0x8006C03C, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if (shell_consume_button(12) || shell_consume_button(7)) {
        item = screen->selected;
        id = item->index;
        if (id == 0) {
            shell_play_sample(6);
            return 2;
        }
        if (id == 1) {
            shell_play_sample(6);
            return 12;
        }
        if (id == 2) {
            shell_play_sample(6);
            return 6;
        }
        if (id == 3) {
            shell_play_sample(6);
            return shell_session.unsaved ? 7 : 9;
        }
        image = item->image;
        if (!image->index) {
            shell_play_sample(6);
            return id == 4 ? 12 : 9;
        }
        shell_play_sample(7);
        return 8;
    }
    if (shell_consume_button(6)) {
        item = screen->selected;
        id = item->index;
        if (id == 4 || id == 5) {
            shell_play_sample(7);
            return 8;
        }
    }
    if (shell_consume_button(2) || shell_consume_button(14) ||
        shell_consume_button(0) || shell_consume_button(16)) {
        shell_play_sample(5);
        item = screen->selected;
        id = item->index;
        return id - 4 < 2 ? 11 : 3;
    }
    if (shell_consume_button(3) || shell_consume_button(15) ||
        shell_consume_button(1) || shell_consume_button(17)) {
        shell_play_sample(5);
        item = screen->selected;
        id = item->index;
        return id - 4 < 2 ? 10 : 4;
    }
    return 0;
}

void slide_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006CA5C, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void slide_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006CA80, "SHELL.BIN");
    slide_menu_leave(screen);
}

void slide_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *item;
    SCREEN_STATE *target;
    uint32 active, page;
    FUNCTION_MARKER(0x8006CAB0, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (!screen->back_requested && (sint32)shell_screens.slides.page < 11) {
            item = screen->selected;
            target = item->target;
            shell_screens.active = target;
        } else {
            target = shell_find_screen("m_gallery");
            shell_screens.active = target;
            shell_screens.slides.page = 1;
        }
        return;
    }
    if (event == 2) {
        page = shell_screens.slides.page;
        shell_screens.slides.page = page + 1;
        shell_fade_out();
    } else if (event == 3) {
        screen->back_requested = 1;
        shell_fade_out();
    }
}

void slide_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006CC78, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
