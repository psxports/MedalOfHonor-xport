#include "batch.h"
#include <stdio.h>

/* shell war events, original mips and ghidra reviewed */

void war_menu_event(SCREEN_STATE *screen, uint32 event)
{
    uint32 active = screen_transition.complete;
    SHELL_GROUP *selected;
    SCREEN_STATE *target;
    uint32 identifier, primary, mission;
    char movie_name[16];
    FUNCTION_MARKER(0x8005C5D0, "SHELL.BIN");
    if (active == 0) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (screen->back_requested != 0) {
            shell_screens.active = shell_find_screen("m_title");
            return;
        }
        selected = screen->selected;
        identifier = selected->index;
        if (identifier == 4) {
            progress_new_campaign();
            shell_prepare_level(1);
            mission = player_progress.mission;
            /* preparation fixes mission at zero, so the name fits these sixteen bytes */
            snprintf(movie_name, sizeof(movie_name),
                "m_movie_b%d", (sint32)(mission + 1));
            target = shell_find_screen(movie_name);
            shell_screens.active = target;
            movie_route.return_to_title = 0;
        } else if (identifier == 3 && shell_session.has_profile == 0) {
            shell_screens.active = shell_find_screen("m_pname");
        } else {
            shell_screens.active = selected->target;
        }
        return;
    }
    if (event == 10) {
        war_menu.choice = 4;
        war_menu_show_confirmation(screen, 1, 1);
        return;
    }
    if (event == 11) {
        war_menu.confirming = 0;
        war_menu.choice = 4;
        war_menu_show_confirmation(screen, 0, 1);
        return;
    }
    if (event == 12) {
        primary = war_menu.choice != 4;
        war_menu.choice = primary ? 4 : 5;
        war_menu_show_confirmation(screen, 1, primary);
        return;
    }
    if (event == 13) {
        war_menu.choice = 4;
        war_menu_show_confirmation(screen, 0, 1);
        shell_fade_out();
        return;
    }
    if (event == 7) {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 2) {
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4) {
        shell_move_selection(screen, event != 3);
    } else if (event == 5 || event == 6) {
        shell_cycle_image(screen->selected, event != 6, NULL);
    }
}
