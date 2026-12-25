#include "batch.h"

void calibration_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x8003FFDCu, "SHELL.BIN");

    group = screen->layers[0];
    image = 0u;
    if (group && (sint32)(group->image_count - 1u) >= 3) {
        image = group->first_image;
        while (image && image->index != 3u) {
            image = image->next;
        }
    }
    image->translucent = 1u;
    image->blend_mode = 0u;
    shell_load_screen_resource(screen, "data\\scr1\\mcalib.rsc", 0);
    calibration_select_feedback(screen, 3u);
    calibration_set_mode(screen, 0u);
    calibration_show_group_images(screen, 1u);
    screen->disconnect_frames = 0u;
    shell_calibration.disconnected = 0u;
}

