#include "batch.h"

uint32 audio_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, selected;
    FUNCTION_MARKER(0x8003E9B8, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if ((shell_consume_button(12) & 255) || (shell_consume_button(7) & 255)) {
        selected = screen->selected->index;
        if (selected - 2 < 2) shell_play_sample(11);
        else if (selected < 2) shell_play_sample(14);
        return 5;
    }
    if (shell_consume_button(6) & 255) {
        shell_play_sample(7);
        return 2;
    }
    if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

uint32 layout_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, alternate;
    FUNCTION_MARKER(0x8004315C, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    alternate = shell_calibration.player;
    if ((shell_consume_button(alternate ? 32 : 24) & 255) ||
        (shell_consume_button(alternate ? 30 : 22) & 255)) {
        shell_play_sample(6);
        return 2;
    }
    if (shell_consume_button(alternate ? 31 : 23) & 255) {
        shell_play_sample(7);
        return 5;
    }
    if ((shell_consume_button(alternate ? 26 : 18) & 255) ||
        (shell_consume_button(alternate ? 28 : 20) & 255)) {
        shell_play_sample(31);
        return 3;
    }
    if ((shell_consume_button(alternate ? 27 : 19) & 255) ||
        (shell_consume_button(alternate ? 29 : 21) & 255)) {
        shell_play_sample(31);
        return 4;
    }
    return 0;
}
