#include "batch.h"

uint32 enigma_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, selected;
    FUNCTION_MARKER(0x80048A34, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    if (shell_consume_button(6) & 255) {
        shell_play_sample(7);
        return 2;
    }
    if ((shell_consume_button(7) & 255) || (shell_consume_button(12) & 255)) {
        selected = screen->selected->image->index;
        if (selected == 18) shell_play_sample(17);
        else if (selected != 27) shell_play_sample(15);
        return 10;
    }
    if ((shell_consume_button(0) & 255) || (shell_consume_button(16) & 255)) {
        shell_play_sample(5);
        return 7;
    }
    if ((shell_consume_button(1) & 255) || (shell_consume_button(17) & 255)) {
        shell_play_sample(5);
        return 8;
    }
    if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
        shell_play_sample(5);
        return 6;
    }
    if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
        shell_play_sample(5);
        return 5;
    }
    return 0;
}
