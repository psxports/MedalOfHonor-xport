#include "batch.h"

uint32 calibration_input(SCREEN_STATE *screen)
{
    uint32 button_offset, axis;
    FUNCTION_MARKER(0x800410BCu, "SHELL.BIN");

    if ((sint32)screen->feedback_frames > 0) return 0u;
    if ((sint32)screen->disconnect_frames > 0) return 0u;
    if (!screen_transition.input_enabled) return 0u;
    button_offset = shell_calibration.player ? 8u : 0u;

    if ((shell_consume_button(24u + button_offset) & 255u) ||
        (shell_consume_button(22u + button_offset) & 255u)) {
        if (shell_calibration.mode) return 5u;
        shell_play_sample(6);
        return 5u;
    }
    if (shell_consume_button(23u + button_offset) & 255u) {
        shell_play_sample(7);
        if (!shell_calibration.mode) return 2u;
        axis = shell_calibration.stick;
        calibration_reset_stick();
        calibration_select_feedback(screen, 3);
        calibration_set_mode(screen, 0u);
        if (axis == 1u) shell_move_selection(screen, 1);
        return 0u;
    }
    if ((shell_consume_button(25u + button_offset) & 255u) &&
        shell_calibration.mode == 1u) {
        shell_play_sample(7);
        return 6u;
    }
    if (shell_calibration.mode) return 0u;
    if ((shell_consume_button(18u + button_offset) & 255u) ||
        (shell_consume_button(20u + button_offset) & 255u)) {
        shell_play_sample(5);
        return 3u;
    }
    if ((shell_consume_button(19u + button_offset) & 255u) ||
        (shell_consume_button(21u + button_offset) & 255u)) {
        shell_play_sample(5);
        return 4u;
    }
    return 0u;
}

