#include "batch.h"

uint32 slide_menu_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x8006CC9C, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7)) {
        shell_play_sample(6);
        return 2;
    }
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        return 3;
    }
    return 0;
}

uint32 dwiemp_menu_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x8006D600, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7)) {
        shell_play_sample(6);
        return 2;
    }
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        return 3;
    }
    return 0;
}
