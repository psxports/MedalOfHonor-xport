#include "batch.h"
#include <stdlib.h>
#include <string.h>

void dwiemp_menu_enter(SCREEN_STATE *screen)
{
    uint32 mode, raw_page;
    sint32 chapter, page;
    FUNCTION_MARKER(0x8006D050, "SHELL.BIN");
    mode = shell_screens.slides.bonus_mode;
    if (mode == 1)
    {
        chapter = 15;
        page = 1;
    }
    else if (mode == 2)
    {
        chapter = 15;
        page = 2;
    }
    else
    {
        raw_page = shell_screens.slides.bonus_page;
        chapter = (sint32)(raw_page - 1) / 10 + 1;
        page = (sint32)raw_page % 10;
        if (page == 0) page = 10;
    }
    shell_load_slide(screen, mode == 3 ? "mdwiteam\\" : "mdwiemp\\", chapter, page);
}
