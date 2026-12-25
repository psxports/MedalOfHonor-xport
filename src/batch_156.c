#include "batch.h"
#include <stdlib.h>

void video_select_sequence(const SHELL_GROUP *descriptor)
{
    static const uint8 still[] = {16, 255};
    static const uint8 shake[] = {16, 17, 18, 19, 255};
    static const uint8 flash[] = {14, 15, 255};
    static const uint8 camera_a[] = {9, 10, 11, 12, 13, 255};
    static const uint8 camera_b[] = {3, 4, 5, 6, 7, 8, 255};
    static const uint8 *const sequences[3][2] = {
        {still, shake},
        {NULL, flash},
        {camera_a, camera_b}
    };
    VIDEO_PREVIEW *preview = &shell_screens.preview;
    preview->sequence = NULL;
    if (descriptor->index < 3) {
        uint32 id = descriptor->image->index;
        if (id >= 2) abort();
        preview->sequence = sequences[descriptor->index][id];
    }
    preview->frame = 0;
}

void video_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *descriptor;
    FUNCTION_MARKER(0x80066E08, "SHELL.BIN");
    shell_load_screen_resource(screen, "data\\scr2\\mvideo.rsc", 0);
    screen->back_requested = 0;
    descriptor = screen->selected;
    video_select_sequence(descriptor);
}

void video_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80066EA4, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void video_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80066EC8, "SHELL.BIN");
    video_menu_leave(screen);
}

void video_menu_event(SCREEN_STATE *screen, uint32 event)
{
    uint8 enabled;
    SHELL_GROUP *descriptor;
    SCREEN_STATE *target;
    FUNCTION_MARKER(0x80066EF8, "SHELL.BIN");
    enabled = screen_transition.complete;
    if (!enabled)
        return;
    if (screen_transition.direction == 2)
    {
        screen->leave = 1;
        if (!screen->back_requested)
        {
            descriptor = screen->selected;
            target = descriptor->target;
        }
        else
            target = shell_find_screen("m_title");
        shell_screens.active = target;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (event == 3)
        shell_move_selection(screen, 0);
    if (event == 4)
        shell_move_selection(screen, 1);
    if (event == 5 || event == 6)
    {
        descriptor = screen->selected;
        shell_cycle_image(descriptor, event == 5, &video_options);
    }
    if (event - 3 < 4)
    {
        descriptor = screen->selected;
        video_select_sequence(descriptor);
    }
}

void video_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006743C, "SHELL.BIN");
    VIDEO_PREVIEW *preview = &shell_screens.preview;
    SHELL_IMAGE *selected = NULL;
    if (preview->sequence) {
        selected = shell_find_image(screen->layers[0], preview->sequence[preview->frame]);
        if (selected) selected->hidden = 0;
        if (!preview->timer) {
            preview->timer = 3;
            if (preview->sequence[++preview->frame] == 255) preview->frame = 0;
        } else --preview->timer;
    } else preview->timer = 3;
    shell_draw_screen(screen, 0);
    if (preview->sequence && selected) selected->hidden = 1;
}
