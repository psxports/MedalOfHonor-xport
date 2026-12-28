#include "shell_calibration.h"

#include "diagnostics.h"
#include "shell_audio.h"
#include "shell_callbacks.h"
#include "shell_input.h"
#include "shell_render.h"
#include "shell_screens.h"
#include "shell_session.h"

static void calibration_sample(SCREEN_STATE *scr, uint32 stick_idx, STICK_POINT *sample_point);
static void calibration_set_mode(SCREEN_STATE *scr, uint32 mode);
static void calibration_show_grp_images(SCREEN_STATE *scr, uint32 enabled);
static void calibration_select_feedback(SCREEN_STATE *scr, sint32 selection);

void calibration_enter(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8003FFDC, "SHELL.BIN");

    grp = scr->layers[0];
    image = 0;
    if (grp && (sint32)(grp->image_count - 1) >= 3)
    {
        image = grp->first_image;
        while (image && image->idx != 3)
        {
            image = image->next;
        }
    }
    image->translucent = 1;
    image->blend_mode = 0;
    shell_load_scr_res(scr, "data\\scr1\\mcalib.rsc", 0);
    calibration_select_feedback(scr, 3);
    calibration_set_mode(scr, 0);
    calibration_show_grp_images(scr, 1);
    scr->disconnect_frames = 0;
    shell_calibration.disconnected = 0;
}

void calibration_event(SCREEN_STATE *scr, uint32 event)
{
    uint32 selection;
    uint32 accepted;
    STICK_POINT *sample_point;
    const STICK_POINT *points;
    FUNCTION_MARKER(0x80040100, "SHELL.BIN");

    if (!scr_transition.complete)
        return;
    if (scr_transition.dir == 2)
    {
        scr->leave = 1;
        shell_scrs.active = scr->sel->target;
        return;
    }
    if ((sint32)scr->disconnect_frames > 0)
    {
        scr->disconnect_frames -= 1;
        return;
    }
    if ((sint32)scr->feedback_frames > 0)
    {
        calibration_show_grp_images(scr, 0);
        scr->feedback_frames -= 1;
        return;
    }
    calibration_select_feedback(scr, 3);
    calibration_show_grp_images(scr, 1);
    if (scr->advance_after_feedback)
    {
        scr->advance_after_feedback = 0;
        calibration_set_mode(scr, 0);
        if (!shell_calibration.stick)
            shell_move_selection(scr, 1);
    }
    if (shell_calibration.disconnected)
    {
        calibration_select_feedback(scr, 3);
        calibration_set_mode(scr, 0);
        calibration_reset_stick();
        shell_fade_out();
        return;
    }
    if (shell_pad_mode(shell_calibration.player) != 1)
    {
        shell_calibration.disconnected = 1;
        scr->disconnect_frames = 15;
        return;
    }
    if (event == 2)
    {
        shell_fade_out();
        return;
    }
    if (shell_calibration.mode == 1)
    {
        if (event == 6)
        {
            calibration_select_feedback(scr, 3);
            calibration_set_mode(scr, 1);
            calibration_reset_stick();
            return;
        }
        selection = scr->sel->idx;
        sample_point = NULL;
        if (selection >= 2 && selection <= 6)
        {
            sample_point = &shell_calibration.active->points[selection - 2];
        }
        else
        {
            trap(8);
        }
        calibration_sample(scr, shell_calibration.stick, sample_point);
    }
    if (event == 5)
    {
        if (!shell_calibration.mode)
        {
            selection = scr->sel->idx;
            if (selection == 0)
                shell_calibration.stick = 0;
            else if (selection == 1)
                shell_calibration.stick = 1;
            else
                trap(8);
            calibration_set_mode(scr, 1);
            calibration_reset_stick();
            return;
        }
        selection = scr->sel->idx;
        accepted = 0;
        if (selection >= 2 && selection <= 6)
        {
            points = shell_calibration.active->points;
            if (selection == 2)
            {
                if (points[0].x - 108u < 41)
                {
                    accepted = (uint32)points[0].y >= 108 && (uint32)points[0].y < 149;
                }
            }
            else if (selection == 3)
            {
                if (points[1].x < 21)
                    accepted = points[1].y < 21;
            }
            else if (selection == 4)
            {
                if (points[2].x >= 235)
                    accepted = points[2].y < 21;
            }
            else if (selection == 5)
            {
                if (points[3].x >= 235)
                    accepted = points[3].y >= 235;
            }
            else
            {
                if (points[4].x < 21)
                    accepted = points[4].y >= 235;
            }
            if (!accepted)
            {
                shell_play_sample(7);
                calibration_select_feedback(scr, 3);
                calibration_select_feedback(scr, 5);
                scr->feedback_frames = 60;
            }
            else
            {
                shell_play_sample(6);
                if (selection == 6)
                {
                    calibration_select_feedback(scr, 3);
                    calibration_select_feedback(scr, 6);
                    scr->feedback_frames = 60;
                    scr->advance_after_feedback = 1;
                }
                else
                {
                    shell_move_selection(scr, 1);
                }
            }
        }
        return;
    }
    if (event == 3)
        shell_move_selection(scr, 0);
    if (event == 4)
        shell_move_selection(scr, 1);
}

static void calibration_sample(SCREEN_STATE *scr, uint32 stick_idx, STICK_POINT *sample_point)
{
    const CALIBRATION_BOUNDS *bounds;
    SHELL_GROUP *grp;
    SHELL_IMAGE *marker;
    uint32 x, y, lower_x, lower_y;
    uint32 product, pos_x, pos_y;
    sint32 converted_x;
    FUNCTION_MARKER(0x80040B78, "SHELL.BIN");

    bounds = &scr->layout.stick;
    grp = scr->layers[0];
    marker = 0;
    if (grp && (sint32)(grp->image_count - 1) >= 4)
    {
        marker = grp->first_image;
        while (marker && marker->idx != 4)
        {
            marker = marker->next;
        }
    }
    marker->hidden = 0;
    const uint8 *axes = shell_stick_axes(shell_calibration.player != 0, stick_idx != 0);
    x = axes[0];
    y = axes[1];
    sample_point->x = (uint8)x;
    sample_point->y = (uint8)y;

    lower_x = bounds->left;
    product = x * (bounds->right - lower_x);
    converted_x = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f));
    lower_y = bounds->top;
    product = y * (bounds->bottom - lower_y);
    pos_x = converted_x + lower_x;
    pos_y = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f)) + lower_y;
    marker->x = pos_x;
    marker->y = pos_y;
}

void calibration_draw(SCREEN_STATE *scr)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *stick0_image, *stick1_image;
    FUNCTION_MARKER(0x80040FBC, "SHELL.BIN");

    grp = scr->layers[0];
    stick0_image = 0;
    if (grp)
    {
        stick0_image = grp->first_image;
        while (stick0_image && (sint16)stick0_image->width != 0x378)
        {
            stick0_image = stick0_image->next;
        }
    }
    stick1_image = 0;
    if (grp)
    {
        stick1_image = grp->first_image;
        while (stick1_image && (sint16)stick1_image->width != 999)
        {
            stick1_image = stick1_image->next;
        }
    }
    stick1_image->hidden = 1;
    stick0_image->hidden = 1;
    if ((sint32)scr->sel->idx >= 2)
    {
        if (!shell_calibration.stick)
        {
            stick0_image->hidden = 0;
            stick1_image->hidden = 1;
        }
        else
        {
            stick1_image->hidden = 0;
        }
    }
    shell_draw_scr(scr, 0);
}

uint32 calibration_input(SCREEN_STATE *scr)
{
    uint32 button_offset, stick_idx;
    FUNCTION_MARKER(0x800410BC, "SHELL.BIN");

    if ((sint32)scr->feedback_frames > 0 || (sint32)scr->disconnect_frames > 0 || !scr_transition.input_enabled)
        return 0;
    button_offset = shell_calibration.player ? 8 : 0;

    if (shell_consume_button(24 + button_offset) & 255 || shell_consume_button(22 + button_offset) & 255)
    {
        if (shell_calibration.mode)
            return 5;
        shell_play_sample(6);
        return 5;
    }
    if (shell_consume_button(23 + button_offset) & 255)
    {
        shell_play_sample(7);
        if (!shell_calibration.mode)
            return 2;
        stick_idx = shell_calibration.stick;
        calibration_reset_stick();
        calibration_select_feedback(scr, 3);
        calibration_set_mode(scr, 0);
        if (stick_idx == 1)
            shell_move_selection(scr, 1);
        return 0;
    }
    if (shell_consume_button(25 + button_offset) & 255 && shell_calibration.mode == 1)
    {
        shell_play_sample(7);
        return 6;
    }
    if (shell_calibration.mode)
        return 0;
    if (shell_consume_button(18 + button_offset) & 255 || shell_consume_button(20 + button_offset) & 255)
    {
        shell_play_sample(5);
        return 3;
    }
    if (shell_consume_button(19 + button_offset) & 255 || shell_consume_button(21 + button_offset) & 255)
    {
        shell_play_sample(5);
        return 4;
    }
    return 0;
}

static void calibration_set_mode(SCREEN_STATE *scr, uint32 mode)
{
    static const uint8 states[2][7] = {
        {1, 1, 0, 0, 0, 0, 0},
        {0, 0, 1, 1, 1, 1, 1},
    };
    SHELL_GROUP *grp, *sel;
    uint32 idx;
    FUNCTION_MARKER(0x80040EC0, "SHELL.BIN");
    if (mode > 1)
        runtime_error("Unsupported calibration mode", 0x80040EC0);
    grp = scr->first_grp;
    for (idx = 0; idx < 7; ++idx)
    {
        grp->disabled = states[mode][idx] == 0;
        grp = grp->next;
    }
    shell_calibration.mode = mode;
    if (mode == 0)
        scr->sel = scr->first_grp;
    else
    {
        sel = 0;
        if (scr)
        {
            if ((sint32)(scr->grp_count - 1) >= 2)
            {
                sel = scr->first_grp;
                while (sel)
                {
                    if (sel->idx == 2)
                        break;
                    sel = sel->next;
                }
            }
        }
        scr->sel = sel;
    }
}

void calibration_leave(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800400AC, "SHELL.BIN");
    shell_release_scr_res(scr);
}

void calibration_release(SCREEN_STATE *scr)
{
    FUNCTION_MARKER(0x800400D0, "SHELL.BIN");
    calibration_leave(scr);
}

static void calibration_show_grp_images(SCREEN_STATE *scr, uint32 enabled)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80040E64, "SHELL.BIN");
    grp = scr->first_grp;
    while (grp)
    {
        image = grp->single_image;
        if ((sint16)image->width == 0x309)
            image->hidden = (uint8)enabled == 0;
        grp = grp->next;
    }
}

static void calibration_select_feedback(SCREEN_STATE *scr, sint32 selection)
{
    SHELL_GROUP *grp;
    SHELL_IMAGE *image = 0;
    FUNCTION_MARKER(0x80040DB0, "SHELL.BIN");
    grp = scr->layers[0];
    if (selection == 3)
    {
        for (image = grp->first_image; image; image = image->next)
        {
            if ((sint16)image->width == 0x309)
                image->hidden = 1;
        }
        return;
    }
    if (grp && selection >= 0 && selection <= (sint32)(grp->image_count - 1))
        for (image = grp->first_image; image; image = image->next)
        {
            if ((sint32)image->idx == selection)
                break;
        }
    image->hidden = 0;
}

void calibration_reset_stick(void)
{
    static const STICK_CALIBRATION defaults = {
        {
         {128, 128},
         {0, 0},
         {255, 0},
         {255, 255},
         {0, 255},
         },
    };
    FUNCTION_MARKER(0x80040D10, "SHELL.BIN");
    shell_calibration.active = &pad_calibration[shell_calibration.player].sticks[shell_calibration.stick];
    *shell_calibration.active = defaults;
}

sint32 calibration_create(void)
{
    SCREEN_STATE *scr;
    FUNCTION_MARKER(0x8003FD60, "SHELL.BIN");
    shell_parse_script("global\\script\\mcalib.sst");
    scr = shell_find_scr("m_calib");
    shell_bind_scr(scr, shell_play_anim_sound);
    if (!shell_enable_scr(scr, 28))
        return -1;
    return 0;
}
