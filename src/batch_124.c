#include "batch.h"

MOVIE_ROUTE movie_route;

void movie_screen_event(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected;
    SCREEN_STATE *target;
    uint32 state;
    FUNCTION_MARKER(0x80041E68u, "SHELL.BIN");

    SCREEN_STATE *phases = screen;
    phases->leave = 1;
    phases->event = 0;
    phases->input = 0;
    SsSetSerialVol(0, 0, 0);
    if (movie_route.skip_intro &&
        ((screen && shell_name_equal("m_movie_ea", screen->name)) ||
         (screen && shell_name_equal("m_movie_dwi", screen->name)) ||
         (screen && shell_name_equal("m_movie_moh", screen->name)))) {
        target = shell_find_screen("m_title");
        shell_screens.active = target;
        return;
    }
    if (movie_is_briefing(screen) & 255u) {
        if (movie_route.return_to_title) {
            target = shell_find_screen("m_title");
            shell_screens.active = target;
            movie_route.return_to_title = 0u;
            return;
        }
    } else if (movie_is_gallery(screen) & 255u) {
        if (movie_route.return_to_evaluation) {
            target = shell_find_screen("m_pmeval");
            shell_screens.active = target;
            movie_route.return_to_evaluation = 0u;
            return;
        }
    } else {
        state = movie_route.medals;
        if (state == 2u || state == 1u) {
            if (!movie_route.from_gallery) {
                target = shell_find_screen("m_postmis");
                shell_screens.active = target;
                return;
            }
        } else if (state == 3u) {
            target = shell_find_screen("m_movie_mov_medal");
            shell_screens.active = target;
            movie_route.medals = 2u;
            return;
        }
    }
    selected = screen->selected;
    target = selected->target;
    shell_screens.active = target;
}

