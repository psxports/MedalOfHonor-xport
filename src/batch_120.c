#include "batch.h"

void calibration_event(SCREEN_STATE *screen, uint32 event)
{
    SHELL_GROUP *group;
    uint32 counter, selection, target, mode, player;
    uint32 x, y, accepted;
    STICK_POINT *output;
    const STICK_POINT *points;
    FUNCTION_MARKER(0x80040100u, "SHELL.BIN");

    if (!screen_transition.complete) return;
    if (screen_transition.direction == 2u) {
        group = screen->selected;
        screen->leave = 1;
        shell_screens.active = group->target;
        return;
    }
    counter = screen->disconnect_frames;
    if ((sint32)counter > 0) {
        screen->disconnect_frames = counter - 1u;
        return;
    }
    if ((sint32)screen->feedback_frames > 0) {
        calibration_show_group_images(screen, 0u);
        screen->feedback_frames = screen->feedback_frames - 1u;
        return;
    }
    calibration_select_feedback(screen, 3u);
    calibration_show_group_images(screen, 1u);
    if (screen->advance_after_feedback) {
        screen->advance_after_feedback = 0u;
        calibration_set_mode(screen, 0u);
        if (!shell_calibration.stick)
            shell_move_selection(screen, 1);
    }
    if (shell_calibration.disconnected) {
        calibration_select_feedback(screen, 3u);
        calibration_set_mode(screen, 0u);
        calibration_reset_stick();
        shell_fade_out();
        return;
    }
    player = shell_calibration.player;
    if (shell_pad_mode(player) != 1u) {
        shell_calibration.disconnected = 1u;
        screen->disconnect_frames = 15u;
        return;
    }
    if (event == 2u) {
        shell_fade_out();
        return;
    }
    mode = shell_calibration.mode;
    if (mode == 1u) {
        if (event == 6u) {
            calibration_select_feedback(screen, 3u);
            calibration_set_mode(screen, 1u);
            calibration_reset_stick();
            return;
        }
        group = screen->selected;
        selection = group->index;
        output = NULL;
        if (selection >= 2u && selection <= 6u) {
            output = &shell_calibration.active->points[selection - 2u];
        } else {
            trap(8);
        }
        target = shell_calibration.stick;
        calibration_sample(screen, target, output);
    }
    if (event == 5u) {
        mode = shell_calibration.mode;
        if (!mode) {
            group = screen->selected;
            selection = group->index;
            if (selection == 0u) shell_calibration.stick = 0u;
            else if (selection == 1u) shell_calibration.stick = 1u;
            else trap(8);
            calibration_set_mode(screen, 1u);
            calibration_reset_stick();
            return;
        }
        group = screen->selected;
        selection = group->index;
        accepted = 0u;
        if (selection >= 2u && selection <= 6u) {
            points = shell_calibration.active->points;
            if (selection == 2u) {
                x = points[0].x;
                if (x - 108u < 41u) {
                    y = points[0].y;
                    accepted = y >= 108u && y < 149u;
                }
            } else if (selection == 3u) {
                if (points[1].x < 21u)
                    accepted = points[1].y < 21u;
            } else if (selection == 4u) {
                if (points[2].x >= 235u)
                    accepted = points[2].y < 21u;
            } else if (selection == 5u) {
                if (points[3].x >= 235u)
                    accepted = points[3].y >= 235u;
            } else {
                if (points[4].x < 21u)
                    accepted = points[4].y >= 235u;
            }
            if (!accepted) {
                shell_play_sample(7);
                calibration_select_feedback(screen, 3u);
                calibration_select_feedback(screen, 5u);
                screen->feedback_frames = 60u;
            } else {
                shell_play_sample(6);
                if (selection == 6u) {
                    calibration_select_feedback(screen, 3u);
                    calibration_select_feedback(screen, 6u);
                    screen->feedback_frames = 60u;
                    screen->advance_after_feedback = 1u;
                } else {
                    shell_move_selection(screen, 1);
                }
            }
        }
        return;
    }
    if (event == 3u) shell_move_selection(screen, 0);
    if (event == 4u) shell_move_selection(screen, 1);
}

