#include "batch.h"

uint32 video_menu_input(SCREEN_STATE *screen)
{
    uint8 enabled;
    FUNCTION_MARKER(0x80067584, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if (shell_consume_button(12) || shell_consume_button(7)) {
        shell_play_sample(6);
        return 6;
    }
    if (shell_consume_button(6)) {
        shell_play_sample(7);
        return 2;
    }
    if (shell_consume_button(2) || shell_consume_button(14)) {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(3) || shell_consume_button(15)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}
