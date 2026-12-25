#include "batch.h"

/* full shell MIPS and Ghidra baseline: 880 words */
void name_entry_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 at_end;
    uint32 index;
    FUNCTION_MARKER(0x80075160, "SHELL.BIN");
    if (screen_transition.complete == 0)
        return;
    if (screen_transition.direction == 2)
    {
        SCREEN_STATE *next;
        screen->leave = 1;
        if (name_entry.cancelled == 0)
        {
            group = screen->selected;
            next = group->target;
            shell_screens.active = next;
            return;
        }
        if (shell_screens.postmission.saving != 0)
        {
            next = shell_find_screen("m_postmis");
            shell_screens.active = next;
            shell_screens.postmission.saving = 0;
        }
        else
        {
            next = shell_find_screen("m_war");
            shell_screens.active = next;
        }
        return;
    }
    if (event == 11)
    {
        name_entry.cancelled = 1;
        shell_fade_out();
        return;
    }
    if (event == 5)
    {
        group = screen->selected;
        shell_cycle_image(group, 1, NULL);
        return;
    }
    if (event == 6)
    {
        group = screen->selected;
        shell_cycle_image(group, 0, NULL);
        return;
    }
    if (event == 8)
    {
        group = screen->selected;
        image = group->image;
        at_end = image->next == 0;
        for (index = 0; index < 9; ++index)
        {
            group = screen->selected;
            shell_cycle_image(group, 1, NULL);
        }
        if (at_end != 0)
            return;
        group = screen->selected;
        image = group->image;
        if ((sint32)image->index < 9)
        {
            shell_cycle_image(group, 1, NULL);
            return;
        }
        if (image->next == 0)
            shell_cycle_image(group, 1, NULL);
        return;
    }
    if (event == 10)
    {
        name_entry_select(screen);
        return;
    }
    if (event != 7)
        return;
    group = screen->selected;
    image = group->image;
    at_end = image->next == 0;
    if (at_end != 0)
    {
        for (index = 0; index < 9; ++index)
        {
            group = screen->selected;
            shell_cycle_image(group, 0, NULL);
        }
        group = screen->selected;
        shell_cycle_image(group, 0, NULL);
        return;
    }
    if ((sint32)image->index < 9)
        shell_cycle_image(group, 0, NULL);
    for (index = 0; index < 9; ++index)
    {
        group = screen->selected;
        shell_cycle_image(group, 0, NULL);
    }
}
