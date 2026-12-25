#include "batch.h"
#include <stdlib.h>
#include <stdio.h>

void shell_load_slide(SCREEN_STATE *screen, const char *prefix, sint32 chapter, sint32 page)
{
    static const uint8 image_ids[] = {0, 2, 1};
    static const char panels[] = "lrs";
    char folder[48], path[64];
    int length = snprintf(folder, sizeof(folder), "%s%d\\%d", prefix, chapter, page);
    if (length < 0 || (size_t)length >= sizeof(folder)) abort();
    length = snprintf(path, sizeof(path), "data\\scr3\\%s.rsc", folder);
    if (length < 0 || (size_t)length >= sizeof(path)) abort();
    for (uint32 i = 0; i < 3; ++i) {
        SHELL_IMAGE *image = shell_find_image(screen->layers[0], image_ids[i]);
        if (!image) abort();
        length = snprintf(image->name, sizeof(image->name), "%s\\%c.tim", folder, panels[i]);
        if (length < 0 || (size_t)length >= sizeof(image->name)) abort();
    }
    shell_load_screen_resource(screen, path, 1);
    screen->back_requested = 0;
}

void slide_menu_enter(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006C858, "SHELL.BIN");
    shell_load_slide(screen, "mslide\\m", (sint32)shell_screens.slides.mission, (sint32)shell_screens.slides.page);
}
