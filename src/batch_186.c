#include "batch.h"
#include <stdlib.h>

void postmission_show_rating(SCREEN_STATE *screen)
{
    static const uint32 thresholds[32] = {
        21, 49, 40, 9999,
        5, 9, 35, 17,
        29, 24, 37, 25,
        68, 64, 51, 9999,
        49, 40, 46, 43,
        49, 32, 30, 51,
        45, 53, 26, 26,
        45, 53, 26, 26
    };
    uint32 stage, mission, offset, score;
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 rating = 0, bits, comparison;
    uint64 widened;
    FUNCTION_MARKER(0x8007344C, "SHELL.BIN");
    if (mission_result.success)
    {
        stage = shell_session.stage;
        mission = shell_session.mission;
        offset = (stage << 2) + (mission << 4);
        score = mission_stats.score;
        /* fail fast if the wrapped index leaves the copied table */
        if (offset > 124) abort();
        if (score >= thresholds[offset >> 2])
        {
            rating = 1;
            bits = psx_float_bits(__floatsisf((sint32)mission_result.health));
            bits = __mulsf3PSX(bits, 0x34000000);
            widened = psx_double_bits(__extendsfdf2(psx_float_value(bits)));
            comparison = (uint32)__gtdf2PSX(widened, 0x3FE8000000000000ull);
            if ((sint32)comparison > 0) rating = 2;
        }
    }
    item = shell_find_group(screen, "m_pmeval_overall");
    image = shell_find_image(item, rating);
    item->image = image;
    shell_screens.rating = (uint16)rating;
}
