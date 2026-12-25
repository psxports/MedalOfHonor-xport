#include "batch.h"

uint32 medals_menu_input(SCREEN_STATE *screen)
{
    uint32 active;
    FUNCTION_MARKER(0x8006A600, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if (shell_consume_button(12) || shell_consume_button(7)) {
        shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(6)) {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(2) || shell_consume_button(14)) {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(3) || shell_consume_button(15)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

void postmission_enter(SCREEN_STATE *screen)
{
    uint32 group, stage;
    sint32 limit;
    FUNCTION_MARKER(0x8006AB0C, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mpostmis.rsc", 0);
    screen->back_requested = 0;
    shell_screens.postmission.saving = 0;
    group = shell_session.mission;
    stage = shell_session.stage;
    limit = (sint32)missions[group].stage_count;
    ++stage;
    shell_screens.postmission.final_stage = (sint32)stage >= limit;
    postmission_set_prompt(screen, 0, 0);
}

void postmission_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006ABA4, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void postmission_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006ABC8, "SHELL.BIN");
    postmission_leave(screen);
}

void postmission_enable_group(SCREEN_STATE *screen, SHELL_GROUP *item, uint8 enabled)
{
    uint32 disabled = enabled == 0;
    FUNCTION_MARKER(0x8006ABF8, "SHELL.BIN");

    item->disabled = disabled;
    item->hidden = disabled;
}

void postmission_set_prompt(SCREEN_STATE *screen, uint8 hidden, uint32 mode)
{
    SHELL_GROUP *group, *item, *continue_prompt, *exit_prompt, *selected;
    SHELL_IMAGE *image;
    uint32 id;
    FUNCTION_MARKER(0x8006AC0C, "SHELL.BIN");
    for (id = 3; id < 11; ++id) {
        group = screen->layers[0];
        image = shell_find_image(group, id);
        image->hidden = hidden;
        if (id == 3 || id == 7) {
            if (!shell_session.unsaved) image->hidden = 1;
        } else if (id == 4 || id == 8) {
            if (!mission_result.success || shell_screens.postmission.final_stage) image->hidden = 1;
        } else if (id == 5 || id == 9) {
            if (mission_result.success && shell_screens.postmission.saved) image->hidden = 1;
        }
    }
    for (id = 11; id < 14; ++id) {
        group = screen->layers[0];
        image = shell_find_image(group, id);
        image->hidden = hidden == 0;
    }
    item = shell_find_group(screen, "m_postmis_save");
    postmission_enable_group(screen, item, hidden == 0);
    if (!shell_session.unsaved) postmission_enable_group(screen, item, 0);
    item = shell_find_group(screen, "m_postmis_continue");
    postmission_enable_group(screen, item, hidden == 0);
    if (!mission_result.success || shell_screens.postmission.final_stage) postmission_enable_group(screen, item, 0);
    item = shell_find_group(screen, "m_postmis_replay");
    postmission_enable_group(screen, item, hidden == 0);
    if (mission_result.success && shell_screens.postmission.saved) postmission_enable_group(screen, item, 0);
    item = shell_find_group(screen, "m_postmis_warroom");
    postmission_enable_group(screen, item, hidden == 0);
    continue_prompt = shell_find_group(screen, "m_postmis_contyesno");
    exit_prompt = shell_find_group(screen, "m_postmis_exityesno");
    if (mode == 0) {
        postmission_enable_group(screen, continue_prompt, 0);
        postmission_enable_group(screen, exit_prompt, 0);
        selected = screen->selected;
        id = selected->index;
        if (id == 4 || id == 5) {
            item = shell_find_group(screen, id == 4 ? "m_postmis_continue" : "m_postmis_warroom");
            screen->selected = item;
        } else {
            item = screen->last_group;
            while (item) {
                if (!item->disabled) screen->selected = item;
                item = item->previous;
            }
        }
        return;
    }
    if (mode == 2) {
        postmission_enable_group(screen, continue_prompt, 1);
        postmission_enable_group(screen, exit_prompt, 0);
        screen->selected = continue_prompt;
        return;
    }
    postmission_enable_group(screen, continue_prompt, 0);
    postmission_enable_group(screen, exit_prompt, 1);
    screen->selected = exit_prompt;
    image = shell_find_image(exit_prompt, 1);
    selected = screen->selected;
    selected->image = image;
}
