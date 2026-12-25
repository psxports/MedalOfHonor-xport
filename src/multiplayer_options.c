#include "batch.h"

void multiplayer_options_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *item;
    SCREEN_STATE *target;
    SHELL_IMAGE *image;
    uint32 active, id;
    sint32 sample;
    FUNCTION_MARKER(0x80069284, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active)
        return;
    if (screen_transition.direction == 2)
    {
        screen->leave = 1;
        if (screen->back_requested)
            target = shell_find_screen("m_title");
        else
        {
            item = screen->selected;
            target = item->target;
        }
        shell_screens.active = target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 7)
    {
        screen->back_requested = 1;
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(screen, 0);
    if (event == 4)
        shell_move_selection(screen, 1);
    if (event == 5 || event == 6)
    {
        item = screen->selected;
        if (item)
            shell_cycle_image(item, event != 6, &multiplayer_options);
        item = screen->selected;
        id = item->index;
        if (id == 1)
            sample = 46;
        else if (id == 2)
            sample = 44;
        else
        {
            image = item->image;
            sample = (sint32)image->index < 5 ? 45 : 43;
        }
        shell_play_sample(sample);
    }
}

uint32 multiplayer_options_input(SCREEN_STATE *screen)
{
    uint32 active;
    FUNCTION_MARKER(0x80069948, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active)
        return 0;
    if (shell_consume_button(6))
    {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(18) || shell_consume_button(20))
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(19) || shell_consume_button(21))
    {
        shell_play_sample(5);
        return 4;
    }
    if (shell_consume_button(22) || shell_consume_button(24))
        return 5;
    if (shell_consume_button(30) || shell_consume_button(26) || shell_consume_button(28) || shell_consume_button(27) || shell_consume_button(29) || shell_consume_button(32))
    {
        shell_play_sample(23);
    }
    return 0;
}
