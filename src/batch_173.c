#include "batch.h"

void evaluation_show_weapon(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    SHELL_IMAGE *image;
    uint32 maximum = 0, best = 0, index, value;
    FUNCTION_MARKER(0x800711B0, "SHELL.BIN");
    for (index = 0; index < 13; ++index) {
        value = player_progress.weapon_totals[index];
        if (value >= maximum) {
            maximum = value;
            best = index;
        }
    }
    item = shell_find_group(screen, "m_eval_fav_weapon");
    if (!maximum) {
        item->hidden = 1;
    } else {
        item->hidden = 0;
        image = shell_find_image(item, best);
        item->image = image;
    }
}

void evaluation_format_number(SCREEN_STATE *screen, uint32 value, uint32 row)
{
    FUNCTION_MARKER(0x80071374, "SHELL.BIN");
    shell_write_stat(screen->statistics, row, value);
}

void evaluation_format_stats(SCREEN_STATE *screen)
{
    static const uint8 display_order[10] = {0, 1, 2, 3, 4, 5, 6, 8, 7, 9};
    uint32 shots, hits, numerator, denominator, quotient, product, index;
    uint32 value;
    sint32 percent;
    FUNCTION_MARKER(0x800713C8, "SHELL.BIN");
    value = player_progress.shots;
    evaluation_format_number(screen, value, 0);
    value = player_progress.hits;
    evaluation_format_number(screen, value, 1);
    shots = player_progress.shots;
    if (!shots) {
        percent = 0;
    } else {
        hits = player_progress.hits;
        numerator = shell_stat_float_bits(hits);
        shots = player_progress.shots;
        denominator = shell_stat_float_bits(shots);
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        product = __mulsf3PSX(quotient, 0x42C80000);
        percent = __fixsfsi(psx_float_value(product));
    }
    if (percent > 100) percent = 100;
    if (percent < 0) percent = 0;
    evaluation_format_number(screen, (uint32)percent, 2);
    for (index = 0; index < 10; ++index) {
        value = player_progress.evaluation_totals[display_order[index]];
        evaluation_format_number(screen, value, 3 + index);
    }
}

void evaluation_init_stat_packets(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80071694, "SHELL.BIN");
    shell_init_stat_grid(screen->statistics);
    evaluation_layout_stat_frame(screen, 0);
    evaluation_layout_stat_frame(screen, 1);
}

void evaluation_layout_stat_frame(SCREEN_STATE *screen, uint32 frame)
{
    static const struct { uint32 x, y; } positions[13] = {
        {288, 71}, {224, 81}, {167, 91}, {280, 110},
        {347, 121}, {319, 132}, {125, 159}, {134, 169},
        {134, 178}, {165, 188}, {175, 198}, {333, 187},
        {344, 198},
    };
    FUNCTION_MARKER(0x80071778, "SHELL.BIN");
    for (uint32 row = 0; row < 13; ++row) {
        evaluation_layout_digits(screen, row, frame, positions[row].x, positions[row].y);
    }
}

void evaluation_layout_digits(SCREEN_STATE *screen, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80071834, "SHELL.BIN");
    shell_layout_stat_row(screen, "m_eval_dummy_numbers", row, frame, x, y);
}

uint32 evaluation_input(SCREEN_STATE *screen)
{
    uint8 active;
    FUNCTION_MARKER(0x80071EE8, "SHELL.BIN");
    active = screen_transition.input_enabled;
    if (!active) return 0;
    if ((uint8)shell_consume_button(12) || (uint8)shell_consume_button(7)) {
        shell_play_sample(6);
        return 2;
    }
    if ((uint8)shell_consume_button(6)) {
        shell_play_sample(7);
        return 2;
    }
    return 0;
}
