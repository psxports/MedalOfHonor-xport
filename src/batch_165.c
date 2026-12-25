#include "batch.h"
#include <stdlib.h>

#include <stdio.h>

static SCREEN_STATE *postmis_find_brief_movie(uint32 number)
{
    char name[24];
    snprintf(name, sizeof(name), "m_movie_b%d", (sint32)number);
    return shell_find_screen(name);
}

void postmission_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *item;
    SCREEN_STATE *target;
    uint32 action, number, profile;
    FUNCTION_MARKER(0x8006B664, "SHELL.BIN");
    if (!screen_transition.complete) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        action = shell_screens.postmission.action;
        if (action == 6) {
            if (mission_result.success) progress_apply_result(0);
            if (!shell_session.stage) {
                number = shell_session.mission + 1;
                target = postmis_find_brief_movie(number);
                shell_screens.active = target;
                movie_route.return_to_title = 0;
            } else {
                target = shell_find_screen("m_brief");
                shell_screens.active = target;
            }
            shell_prepare_level(1);
            return;
        }
        if (action == 2) {
            profile = shell_session.has_profile;
            shell_screens.postmission.saving = 1;
            if (!profile) target = shell_find_screen("m_pname");
            else {
                item = screen->selected;
                target = item->target;
            }
            shell_screens.active = target;
            return;
        }
        if (action == 9) {
            if (!shell_screens.postmission.saved && mission_result.success) progress_apply_result(1);
            target = shell_find_screen("m_title");
            shell_screens.active = target;
            return;
        }
        if (action == 12) {
            if (!shell_screens.postmission.saved) progress_apply_result(1);
            shell_prepare_level(1);
            target = shell_find_screen("m_brief");
            shell_screens.active = target;
        }
        return;
    }
    if (event == 2 || event == 6 || event == 9 || event == 12) {
        shell_screens.postmission.action = event;
        shell_fade_out();
        return;
    }
    if (event == 3) shell_move_selection(screen, 0);
    if (event == 4) shell_move_selection(screen, 1);
    if (event == 5) postmission_set_prompt(screen, 1, 2);
    if (event == 7) postmission_set_prompt(screen, 1, 1);
    if (event == 8) postmission_set_prompt(screen, 0, 0);
    if (event == 10 || event == 11) {
        item = screen->selected;
        if (item) shell_cycle_image(item, event != 11, NULL);
    }
}
