#include "batch.h"

void calibration_draw(SCREEN_STATE *screen)
{
    SHELL_GROUP *group, *selected;
    SHELL_IMAGE *first, *second;
    FUNCTION_MARKER(0x80040FBCu, "SHELL.BIN");

    group = screen->layers[0];
    first = 0u;
    if (group) {
        first = group->first_image;
        while (first && (sint16)first->width != 0x378) {
            first = first->next;
        }
    }
    second = 0u;
    if (group) {
        second = group->first_image;
        while (second && (sint16)second->width != 999) {
            second = second->next;
        }
    }
    second->hidden = 1u;
    first->hidden = 1u;
    selected = screen->selected;
    if ((sint32)selected->index >= 2) {
        if (!shell_calibration.stick) {
            first->hidden = 0u;
            second->hidden = 1u;
        } else {
            second->hidden = 0u;
        }
    }
    shell_draw_screen(screen, 0u);
}

