#include "batch.h"

void commendation_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800722C8, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mcommend.rsc", 0);
    screen->back_requested = 0;
    commendation_refresh_page(screen);
}

void commendation_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80072310, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void commendation_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80072334, "SHELL.BIN");
    commendation_leave(screen);
}

void commendation_refresh_page(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected, *item;
    uint32 id;
    const char *name;
    FUNCTION_MARKER(0x80072364, "SHELL.BIN");
    selected = screen->selected;
    id = selected->index;
    name = id == 0 ? "m_commend_medals" : "m_commend_eval";
    item = shell_find_group(screen, name);
    commendation_show_awards(screen, item);
}

void commendation_show_awards(SCREEN_STATE *screen, SHELL_GROUP *group)
{
    SHELL_IMAGE *image;
    uint32 id, mask = 1, flags;
    FUNCTION_MARKER(0x80072554, "SHELL.BIN");

    for (id = 0; id < 11; ++id) {
        if (id == 6) mask <<= 1;
        image = shell_find_image(group, id);
        flags = player_progress.awards;
        image->hidden = (flags & mask) == 0;
        mask <<= 1;
    }
    flags = player_progress.awards;
    if (flags & 0x800) {
        image = shell_find_image(group, 8);
        image->hidden = 1;
        image = shell_find_image(group, 9);
        image->hidden = 1;
    } else if (flags & 0x400) {
        image = shell_find_image(group, 8);
        image->hidden = 1;
    }
}

void commendation_event(SCREEN_STATE *screen, uint32 event)
{
    uint8 active;
    SCREEN_STATE *selected;
    uint32 id, sample;
    FUNCTION_MARKER(0x80072754, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (screen->back_requested) {
            selected = shell_find_screen("m_war");
        } else {
            selected = screen->selected->target;
        }
        shell_screens.active = selected;
        return;
    }
    if (event == 2) {
        id = screen->selected->index;
        sample = id == 0 ? 6 : 31;
        shell_play_sample(sample);
        shell_fade_out();
        return;
    }
    if (event == 7) {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3) {
        shell_move_selection(screen, 0);
        commendation_refresh_page(screen);
    }
    if (event == 4) {
        shell_move_selection(screen, 1);
        commendation_refresh_page(screen);
    }
}

void commendation_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80072AE4, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
