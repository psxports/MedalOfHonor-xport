#include "batch.h"

static SHELL_GROUP *medals_find_id(SCREEN_STATE *screen, uint32 id)
{
    SHELL_GROUP *item;
    uint32 count;
    if (!screen || (sint32)id < 0) return NULL;
    count = screen->group_count - 1;
    if ((sint32)count < (sint32)id) return NULL;
    item = screen->first_group;
    while (item) {
        if (item->index == id) return item;
        item = item->next;
    }
    return NULL;
}

void medals_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    uint32 id, mask = 1, flags, disabled;
    FUNCTION_MARKER(0x80069EE4, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mmedals.rsc", 0);
    screen->back_requested = 0;
    for (id = 0; id < 11; ++id) {
        if (id == 6) mask <<= 1;
        item = medals_find_id(screen, id);
        flags = player_progress.awards;
        disabled = (flags & mask) == 0;
        item->disabled = disabled;
        item->hidden = disabled;
        mask <<= 1;
    }
    flags = player_progress.awards;
    if (flags & 0x800) {
        item = shell_find_group(screen, "m_medals_brz");
        item->disabled = 1;
        item->hidden = 1;
        item = shell_find_group(screen, "m_medals_sil");
        item->disabled = 1;
        item->hidden = 1;
    } else if (flags & 0x400) {
        item = shell_find_group(screen, "m_medals_brz");
        item->disabled = 1;
        item->hidden = 1;
    }
    item = screen->first_group;
    while (item) {
        if (!item->disabled) break;
        item = item->next;
    }
    if (!item) item = screen->first_group;
    screen->selected = item;
}

void medals_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006A2D8, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void medals_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006A2FC, "SHELL.BIN");
    medals_menu_leave(screen);
}

void medals_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *item;
    SCREEN_STATE *target;
    uint32 active;
    FUNCTION_MARKER(0x8006A32C, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (screen->back_requested) target = shell_find_screen("m_title");
        else {
            item = screen->selected;
            target = item->target;
        }
        shell_screens.active = target;
        return;
    }
    if (event == 2) {
        shell_fade_out();
        return;
    }
    if (event == 7) {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3) shell_move_selection(screen, 0);
    if (event == 4) shell_move_selection(screen, 1);
}

void medals_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006A5DC, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
