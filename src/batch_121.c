#include "batch.h"

void calibration_sample(SCREEN_STATE *screen, uint32 axis, STICK_POINT *output)
{
    const CALIBRATION_BOUNDS *bounds;
    SHELL_GROUP *group;
    SHELL_IMAGE *marker;
    uint32 x, y, upper, lower_x, lower_y;
    uint32 product, position_x, position_y;
    sint32 converted_x, converted_y;
    FUNCTION_MARKER(0x80040B78u, "SHELL.BIN");

    bounds = &screen->layout.stick;
    group = screen->layers[0];
    marker = 0u;
    if (group && (sint32)(group->image_count - 1u) >= 4) {
        marker = group->first_image;
        while (marker && marker->index != 4u)
        {
            marker = marker->next;
        }
    }
    marker->hidden = 0u;
    const uint8 *input = shell_stick_axes(shell_calibration.player != 0u, axis != 0u);
    x = input[0];
    y = input[1];
    output->x = (uint8)x;
    output->y = (uint8)y;

    upper = bounds->right;
    lower_x = bounds->left;
    product = x * (upper - lower_x);
    converted_x = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f));
    upper = bounds->bottom;
    lower_y = bounds->top;
    product = y * (upper - lower_y);
    position_x = (uint32)converted_x + lower_x;
    converted_y = __fixsfsi(__divsf3(__floatsisf((sint32)product), 255.0f));
    position_y = (uint32)converted_y + lower_y;
    marker->x = position_x;
    marker->y = position_y;
}

