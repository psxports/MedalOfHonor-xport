#include "batch.h"
#include "xport_trace.h"

void options_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    FUNCTION_MARKER(0x800564ACu, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr1\\moption.rsc", 0);
    screen->back_requested = 0u;
    group = shell_find_group(screen, "m_option_video");
    group->disabled = 1u;
    group->hidden = 1u;
}

void options_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800565D8u, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void options_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800565FCu, "SHELL.BIN");
    options_leave(screen);
}

void options_event(SCREEN_STATE *screen, uint32 event)
{
    uint32 gate = screen_transition.complete;
    FUNCTION_MARKER(0x8005662Cu, "SHELL.BIN");
    if (gate == 0u) return;
    if (screen_transition.direction == 2u) {
        SCREEN_STATE *next;
        screen->leave = 1;
        if (screen->back_requested == 0u) {
            SHELL_GROUP *selected = screen->selected;
            next = selected->target;
        } else {
            next = shell_find_screen("m_title");
        }
        shell_screens.active = next;
        return;
    }
    if (event == 2u) {
        SHELL_GROUP *selected = screen->selected;
        uint32 id = selected->index;
        sint32 sample = id == 0u ? 21 : id == 1u ? 31 : 20;
        shell_play_sample(sample);
        shell_fade_out();
    } else if (event == 7u) {
        screen->back_requested = 1u;
        shell_fade_out();
    } else if (event == 3u) {
        shell_move_selection(screen, 0);
    } else if (event == 4u) {
        shell_move_selection(screen, 1);
    }
}

void options_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80056A04u, "SHELL.BIN");
    shell_draw_screen(screen, 0u);
}
