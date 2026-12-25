#include "batch.h"

void calibration_set_mode(SCREEN_STATE *screen, uint32 mode)
{
    static const uint8 states[2][7] = {
        {1, 1, 0, 0, 0, 0, 0},
        {0, 0, 1, 1, 1, 1, 1},
    };
    SHELL_GROUP *item, *selected;
    uint32 index, count;
    FUNCTION_MARKER(0x80040EC0, "SHELL.BIN");
    if (mode > 1u)
        draft_fail_fast("Unsupported calibration mode", 0x80040EC0u);
    item = screen->first_group;
    for (index = 0; index < 7; ++index)
    {
        item->disabled = states[mode][index] == 0;
        item = item->next;
    }
    shell_calibration.mode = mode;
    if (mode == 0)
        screen->selected = screen->first_group;
    else
    {
        selected = 0;
        if (screen)
        {
            count = screen->group_count;
            if ((sint32)(count - 1) >= 2)
            {
                selected = screen->first_group;
                while (selected)
                {
                    if (selected->index == 2)
                        break;
                    selected = selected->next;
                }
            }
        }
        screen->selected = selected;
    }
}
