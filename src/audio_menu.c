#include "batch.h"

void audio_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *selected;
    SCREEN_STATE *next;
    uint32 selection_id;
    FUNCTION_MARKER(0x8003DFBCu, "SHELL.BIN");

    if (!screen_transition.complete)
        return;
    if (screen_transition.direction == 2u)
    {
        selected = screen->selected;
        screen->leave = 1;
        next = selected->target;
        shell_screens.active = next;
        return;
    }
    if (event == 2u)
    {
        shell_fade_out();
        return;
    }
    if (event == 3u || event == 4u)
    {
        shell_move_selection(screen, event == 4u);
        return;
    }
    if (event != 5u)
        return;

    selected = screen->selected;
    selection_id = selected->index;
    uint32 forward = 1;
    if (selection_id < 2) {
        uint8 *direction = &screen->volume_forward[selection_id];
        forward = *direction == 1;
        SHELL_IMAGE *image = selected->image;
        if (!(forward ? image->next : image->previous)) {
            forward = !forward;
            *direction = (uint8)forward;
        }
    }
    shell_cycle_image(selected, forward, &audio_options);
    if (selection_id < 2) shell_apply_audio();
}
