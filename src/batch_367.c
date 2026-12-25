#include "batch.h"

uint32 controls_menu_input(SCREEN_STATE *screen)
{
    uint32 enabled, selected, image, primary, secondary = 0, alternate, table_index;
    FUNCTION_MARKER(0x800448E0, "SHELL.BIN");
    enabled = screen_transition.input_enabled;
    if (!enabled) return 0;
    selected = screen->selected->index;
    if (!selected) {
        primary = shell_consume_button(30) & 255;
        if (!primary) secondary = shell_consume_button(22) & 255;
        if (primary || secondary) {
            image = screen->selected->image->index;
            if (!image && shell_pad_connected(0) && secondary) {
                shell_play_sample(13);
                return 4;
            }
            image = screen->selected->image->index;
            if (image == 1 && shell_pad_connected(1) && primary) {
                shell_play_sample(13);
                return 4;
            }
            shell_play_sample(23);
            return 0;
        }
        if ((shell_consume_button(2) & 255) || (shell_consume_button(14) & 255)) {
            shell_play_sample(13);
            return 6;
        }
        if ((shell_consume_button(3) & 255) || (shell_consume_button(15) & 255)) {
            shell_play_sample(13);
            return 5;
        }
        if (shell_consume_button(6) & 255) {
            shell_play_sample(7);
            return 2;
        }
        return 0;
    }

    alternate = shell_calibration.player;
    if ((shell_consume_button(alternate ? 26 : 18) & 255) ||
        (shell_consume_button(alternate ? 28 : 20) & 255)) {
        shell_play_sample(5);
        return 3;
    }
    if ((shell_consume_button(alternate ? 27 : 19) & 255) ||
        (shell_consume_button(alternate ? 29 : 21) & 255)) {
        shell_play_sample(5);
        return 4;
    }
    if (shell_consume_button(alternate ? 31 : 23) & 255) {
        shell_play_sample(7);
        return 7;
    }
    selected = screen->selected->index;
    if (selected == 1 || selected == 6) {
        if (!(shell_consume_button(alternate ? 30 : 22) & 255)) return 0;
        selected = screen->selected->index;
        if (selected == 6) {
            table_index = shell_calibration.player;
            if (shell_pad_mode(table_index) != 1) {
                shell_play_sample(7);
                return 0;
            }
            shell_play_sample(6);
        } else {
            shell_play_sample(alternate ? 6 : 13);
        }
        return 2;
    }
    if (!(shell_consume_button(alternate ? 30 : 22) & 255)) return 0;
    shell_play_sample(11);
    return 5;
}
