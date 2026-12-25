#include "batch.h"

static void secret_toggle_sound_and_flag(SCREEN_STATE *screen, SHELL_GROUP *item)
{
    SHELL_IMAGE *image;
    uint32 id, enabled, flags, mask;
    sint32 sample = 13;
    id = item->index;
    if (id == 1) {
        image = item->image;
        enabled = image->index;
        sample = enabled == 1 ? 18 : 19;
    }
    shell_play_sample(sample);
    item = screen->selected;
    image = item->image;
    enabled = image->index;
    id = item->index;
    flags = player_progress.active_cheats;
    mask = 1u << (id & 31);
    player_progress.active_cheats = enabled == 1 ? flags | mask : flags & ~mask;
}

void secret_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *item;
    SCREEN_STATE *target;
    uint32 active;
    FUNCTION_MARKER(0x80067C74, "SHELL.BIN");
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
    if (event == 5 || event == 6) {
        item = screen->selected;
        if (item->disabled) return;
        if (item) {
            shell_cycle_image(item, event != 6, NULL);
            item = screen->selected;
        }
        secret_toggle_sound_and_flag(screen, item);
    }
}

uint32 secret_menu_input(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    uint32 active;
    FUNCTION_MARKER(0x800684E4, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if (shell_consume_button(12) || shell_consume_button(7)) return 5;
    if (shell_consume_button(6)) {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(0) || shell_consume_button(16) ||
        shell_consume_button(2) || shell_consume_button(14)) {
        item = screen->selected;
        if (!item->disabled) shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(1) || shell_consume_button(17) ||
        shell_consume_button(3) || shell_consume_button(15)) {
        item = screen->selected;
        if (!item->disabled) shell_play_sample(5);
        return 4;
    }
    return 0;
}
