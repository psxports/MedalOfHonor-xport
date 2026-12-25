#include "batch.h"

void controls_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *selected, *next;
    uint32 id, extra;
    FUNCTION_MARKER(0x800438A4, "SHELL.BIN");
    if (!screen_transition.complete)
        return;
    if (screen_transition.direction == 2)
    {
        selected = screen->selected;
        screen->leave = 1;
        shell_screens.active = selected->target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        screen->selected = screen->first_group;
        controls_bind_player(screen);
        goto refresh;
    }
    if (event == 3)
    {
        shell_move_selection(screen, 0);
        selected = screen->selected;
        if (!selected->index) shell_move_selection(screen, 0);
        goto refresh;
    }
    if (event == 4)
    {
        selected = screen->selected;
        id = selected->index;
        extra = id - 6 < 2;
        if (!extra && id == 5)
        {
            next = selected->next;
            if (next->disabled)
            {
                next = next->next;
                extra = next->disabled != 0;
            }
        }
        if (extra) shell_move_selection(screen, 1);
        shell_move_selection(screen, 1);
        goto refresh;
    }
    if (event == 5 || event == 6)
    {
        shell_cycle_image(screen->selected, event == 5, control_options);
        selected = screen->selected;
        if (!selected->index)
            controls_bind_player(screen);
    }
refresh:
    controls_update_visibility(screen);
}
