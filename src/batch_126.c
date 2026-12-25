#include "batch.h"

void shell_copy_frame_border(const DVECTOR *position)
{
    struct PSX_RECT rectangle;
    sint32 x, y;
    uint16 raw_x, raw_y;
    FUNCTION_MARKER(0x80042A88, "SHELL.BIN");

    rectangle.x = 512;
    rectangle.y = 0;
    rectangle.w = 320;
    rectangle.h = 39;
    x = position->vx;
    y = position->vy;
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 512;
    rectangle.y = 208;
    rectangle.w = 320;
    rectangle.h = 32;
    raw_y = (uint16)position->vy;
    x = position->vx;
    y = (sint16)(raw_y + 208);
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 512;
    rectangle.y = 39;
    rectangle.w = 49;
    rectangle.h = 169;
    raw_y = (uint16)position->vy;
    x = position->vx;
    y = (sint16)(raw_y + 39);
    MoveImage(&rectangle, x, y);
    DrawSync(0);

    rectangle.x = 787;
    rectangle.y = 39;
    rectangle.w = 45;
    rectangle.h = 169;
    raw_x = (uint16)position->vx;
    raw_y = (uint16)position->vy;
    x = (sint16)(raw_x + 275);
    y = (sint16)(raw_y + 39);
    MoveImage(&rectangle, x, y);
}

void layout_menu_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *selected;
    uint32 enabled;
    FUNCTION_MARKER(0x80042F94, "SHELL.BIN");
    enabled = screen_transition.complete;
    if (!enabled)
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
    if (event == 5)
    {
        SCREEN_STATE *state = screen;
        *state->selection = state->saved_layout;
        shell_fade_out();
        return;
    }
    if (event == 3 || event == 4) shell_move_selection(screen, event == 4);
}
