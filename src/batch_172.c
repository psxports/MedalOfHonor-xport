#include <stdlib.h>
#include <string.h>
#include "batch.h"

void evaluation_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 length;
    FUNCTION_MARKER(0x80070BDC, "SHELL.BIN");
    SCREEN_STATE *state = screen;
    state->statistics = shell_allocate_statistics(13);
    if (!state->statistics) abort();
    shell_load_screen_resource(screen, "data\\scr2\\meval.rsc", 0);
    state->back_requested = 0;
    evaluation_format_stats(screen);
    evaluation_init_stat_packets(screen);
    evaluation_show_weapon(screen);
    evaluation_select_gun_image(screen);
    group = screen->layers[0];
    image = shell_find_image(group, 3);
    length = (uint32)strlen(state->statistics->text[2]);
    image->x = (length << 3) + 0xA7;
}

void evaluation_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80070CBC, "SHELL.BIN");
    SCREEN_STATE *state = screen;
    shell_release_screen_resources(screen);
    if (state->statistics) {
        shell_release_statistics(state->statistics);
        state->statistics = NULL;
    }
}

void evaluation_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80070D00, "SHELL.BIN");
    evaluation_leave(screen);
}

void evaluation_select_gun_image(SCREEN_STATE *screen)
{
    uint32 counts[5], left, right, extra, extra2, index, maximum = 0, best = 0;
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    sint32 id, random;
    FUNCTION_MARKER(0x80070D30, "SHELL.BIN");
    counts[0] = player_progress.evaluation_totals[3];
    counts[1] = player_progress.evaluation_totals[4];
    counts[2] = player_progress.evaluation_totals[5];
    left = player_progress.evaluation_totals[6];
    right = player_progress.evaluation_totals[8];
    extra = player_progress.evaluation_totals[7];
    extra2 = player_progress.evaluation_totals[9];
    counts[3] = left + right;
    counts[4] = extra + extra2;
    for (index = 0; index < 5; ++index) {
        if (counts[index] >= maximum) {
            maximum = counts[index];
            best = index;
        }
    }
    item = shell_find_group(screen, "m_eval_gun_eval");
    if (!maximum) {
        item->hidden = 1;
        return;
    }
    if (!player_progress.refresh_evaluation) {
        item = shell_find_group(screen, "m_eval_gun_eval");
        item->hidden = 0;
        id = (sint32)player_progress.evaluation_image;
        image = shell_find_image(item, id);
        item->image = image;
        return;
    }
    player_progress.refresh_evaluation = 0;
    switch (best) {
    case 0:
        random = random_next();
        id = random % 5 + 13;
        break;
    case 1:
        random = random_next();
        id = random % 4 + 5;
        break;
    case 2:
        random = random_next();
        id = random % 4 + 9;
        break;
    case 3:
        random = random_next();
        id = random % 3 + 2;
        break;
    case 4:
        random = random_next();
        id = random % 2;
        break;
    default:
        id = 13;
        break;
    }
    player_progress.evaluation_image = id;
    item->hidden = 0;
    image = shell_find_image(item, id);
    item->image = image;
}

void evaluation_event(SCREEN_STATE *screen, uint32 event)
{
    uint8 active;
    SCREEN_STATE *selected;
    FUNCTION_MARKER(0x80071B00, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (screen->back_requested) {
            selected = shell_find_screen("m_title");
        } else {
            selected = screen->selected->target;
        }
        shell_screens.active = selected;
        return;
    }
    if (event == 2 || event == 7) {
        if (event == 7) screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3) shell_move_selection(screen, 0);
    if (event == 4) shell_move_selection(screen, 1);
}

void evaluation_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80071DB0, "SHELL.BIN");
    evaluation_submit_stat_packets(screen);
    shell_draw_screen(screen, 0);
}
