#include <stdlib.h>
#include <string.h>
#include "batch.h"

uint32 commendation_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x80072B08, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7)) return 2;
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        return 7;
    }
    if ((uint8)shell_consume_button(2) || (uint8)shell_consume_button(14)) {
        shell_play_sample(5);
        return 3;
    }
    if ((uint8)shell_consume_button(3) || (uint8)shell_consume_button(15)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

uint32 options_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x80056A28, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7)) return 2;
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        return 7;
    }
    if ((uint8)shell_consume_button(2) || (uint8)shell_consume_button(14)) {
        shell_play_sample(5);
        return 3;
    }
    if ((uint8)shell_consume_button(3) || (uint8)shell_consume_button(15)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

void postmission_evaluation_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 mode, player, length;
    FUNCTION_MARKER(0x80072FBC, "SHELL.BIN");
    SCREEN_STATE *state = screen;
    state->statistics = shell_allocate_statistics(15);
    if (!state->statistics) abort();
    shell_load_screen_resource(screen, "data\\scr2\\mpmeval.rsc", 0);
    state->back_requested = 0;
    mode = shell_session.mode;
    if (mode != 3) {
        player = mission_result.success;
        shell_screens.postmission.saved = 0;
        if (player) shell_session.unsaved = 1;
    }
    postmission_format_stats(screen);
    postmission_init_stat_packets(screen);
    postmission_show_favorite_weapon(screen);
    postmission_show_stage(screen);
    postmission_show_hit_group(screen);
    postmission_show_rating(screen);
    postmission_show_cheat(screen);
    postmission_show_failure(screen);
    postmission_show_awards(screen);
    group = screen->layers[0];
    image = shell_find_image(group, 3);
    length = (uint32)strlen(state->statistics->text[4]);
    image->x = (length << 3) + 0xA7;
}

void postmission_evaluation_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800730F4, "SHELL.BIN");
    SCREEN_STATE *state = screen;
    shell_release_screen_resources(screen);
    if (state->statistics) {
        shell_release_statistics(state->statistics);
        state->statistics = NULL;
    }
}

void postmission_evaluation_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80073138, "SHELL.BIN");
    postmission_evaluation_leave(screen);
}

void postmission_show_awards(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 player, flags = 0;
    FUNCTION_MARKER(0x80073168, "SHELL.BIN");
    player = mission_result.success;
    movie_route.medals = 0;
    if (player) {
        flags = progress_new_awards(0);
        if ((flags & 0x900) == 0x900) movie_route.medals = 3;
        else if (flags & 0x100) movie_route.medals = 2;
        else if (flags & 0x800) movie_route.medals = 1;
    }
    group = screen->layers[0];
    image = shell_find_image(group, 4);
    image->hidden = flags == 0;
}

void postmission_show_failure(SCREEN_STATE *screen)
{
    uint8 hidden;
    SHELL_GROUP *group;
    SHELL_IMAGE *first, *second;
    FUNCTION_MARKER(0x80073264, "SHELL.BIN");
    hidden = mission_result.success != 0;
    group = screen->layers[0];
    first = shell_find_image(group, 6);
    group = screen->layers[0];
    second = shell_find_image(group, 7);
    first->hidden = hidden;
    second->hidden = hidden;
}

void postmission_show_cheat(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 result, flags;
    uint8 enabled;
    FUNCTION_MARKER(0x8007336C, "SHELL.BIN");
    result = progress_earned_cheat(0);
    group = screen->layers[0];
    image = shell_find_image(group, 5);
    enabled = result;
    if (!enabled) {
        flags = progress_new_awards(0);
        if ((flags & 0x800) && !(player_progress.unlocked_cheats & 0x80)) enabled = 1;
    }
    image->hidden = enabled == 0;
}
