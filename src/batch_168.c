#include "batch.h"

void dwiemp_menu_leave(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006D370, "SHELL.BIN");
    shell_release_screen_resources(screen);
}

void dwiemp_menu_release(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006D394, "SHELL.BIN");
    dwiemp_menu_leave(screen);
}

void dwiemp_menu_event(SCREEN_STATE *screen, uint32 event)
{
    uint8 active;
    SCREEN_STATE *selected;
    uint32 mode;
    FUNCTION_MARKER(0x8006D3C4, "SHELL.BIN");
    active = screen_transition.complete;
    if (!active) return;
    if (screen_transition.direction == 2) {
        screen->leave = 1;
        if (!screen->back_requested) {
            mode = shell_screens.slides.bonus_mode;
            if ((mode != 0 || (sint32)shell_screens.slides.bonus_page < 18) &&
                (mode != 3 || (sint32)shell_screens.slides.bonus_page < 22) && mode != 1 && mode != 2) {
                selected = screen->selected->target;
                shell_screens.active = selected;
                return;
            }
        }
        selected = shell_find_screen("m_title");
        shell_screens.active = selected;
        shell_screens.slides.bonus_page = 1;
        shell_screens.slides.bonus_mode = 0;
        return;
    }
    if (event == 2) {
        uint32 page = shell_screens.slides.bonus_page;
        shell_screens.slides.bonus_page = page + 1;
    } else if (event == 3) {
        screen->back_requested = 1;
    } else {
        return;
    }
    shell_fade_out();
}

void dwiemp_menu_draw(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x8006D5DC, "SHELL.BIN");
    shell_draw_screen(screen, 0);
}
