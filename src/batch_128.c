#include "batch.h"

void controls_update_visibility(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    uint32 device, calibration_disabled, vibration_disabled;
    SHELL_IMAGE *image6, *image7, *image3, *image4, *image5;
    SHELL_GROUP *selected;
    uint32 vibration;
    FUNCTION_MARKER(0x80044284, "SHELL.BIN");
    device = shell_pad_mode(shell_calibration.player);
    calibration_disabled = device != 1;
    vibration_disabled = device != 2;

    item = shell_find_group(screen, "m_ctrl_i_player_config");
    item->single_image->hidden = 0;
    image6 = shell_find_image(screen->layers[0], 6);
    image7 = shell_find_image(screen->layers[0], 7);
    image6->hidden = 1;
    image7->hidden = 1;

    item = shell_find_group(screen, "m_ctrl_i_calb");
    item->hidden = calibration_disabled;
    item->disabled = calibration_disabled;
    item = shell_find_group(screen, "m_ctrl_vibration");
    item->hidden = vibration_disabled;
    item->disabled = vibration_disabled;

    image3 = shell_find_image(screen->layers[0], 3);
    image3->hidden = !vibration_disabled || !calibration_disabled;
    image4 = shell_find_image(screen->layers[0], 4);
    image5 = shell_find_image(screen->layers[0], 5);
    if (vibration_disabled) {
        image4->hidden = 1;
        image5->hidden = 1;
    } else {
        if (!shell_calibration.player)
            vibration = game_settings.controls[0].vibration;
        else
            vibration = game_settings.controls[1].vibration;
        if (vibration == 1) {
            image4->hidden = 0;
            image5->hidden = 1;
        } else {
            image4->hidden = 1;
            image5->hidden = 0;
        }
    }

    selected = screen->selected;
    if (selected->disabled) shell_move_selection(screen, 0);
}
