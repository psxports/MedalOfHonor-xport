#include "batch.h"
#include "xport_trace.h"

void postmission_format_number(SCREEN_STATE *screen, uint32 value, uint32 row)
{
    FUNCTION_MARKER(0x80073CEC, "SHELL.BIN");
    shell_write_stat(screen->statistics, row, value);
}

/* full shell MIPS and Ghidra baseline: 224 words */
void postmission_format_stats(SCREEN_STATE *screen)
{
    uint32 value;
    uint32 left;
    uint32 right;
    uint32 last;
    uint32 numerator;
    uint32 denominator;
    uint32 quotient;
    sint32 percentage = 0;
    FUNCTION_MARKER(0x80073D40, "SHELL.BIN");
    value = mission_result.completed;
    postmission_format_number(screen, value, 0);
    value = mission_result.objectives;
    postmission_format_number(screen, value, 1);
    value = mission_stats.shots;
    postmission_format_number(screen, value, 2);
    value = mission_stats.hits;
    postmission_format_number(screen, value, 3);
    if (mission_stats.shots != 0)
    {
        numerator = shell_stat_float_bits(mission_stats.hits);
        denominator = shell_stat_float_bits(mission_stats.shots);
        quotient = psx_float_bits(__divsf3(psx_float_value(numerator), psx_float_value(denominator)));
        percentage = __fixsfsi(psx_float_value(__mulsf3PSX(quotient, 0x42C80000)));
    }
    if (percentage > 100)
        percentage = 100;
    postmission_format_number(screen, (uint32)percentage, 4);
    value = mission_stats.hits_taken;
    postmission_format_number(screen, value, 5);
    value = mission_stats.objects_destroyed;
    postmission_format_number(screen, value, 6);
    value = mission_stats.score;
    postmission_format_number(screen, value, 7);
    value = mission_stats.hit_groups[0];
    postmission_format_number(screen, value, 8);
    left = mission_stats.hit_groups[1];
    right = mission_stats.part_hits[7];
    value = left - right;
    postmission_format_number(screen, value, 9);
    value = mission_stats.part_hits[7];
    postmission_format_number(screen, value, 10);
    left = mission_stats.part_hits[9];
    right = mission_stats.part_hits[11];
    last = mission_stats.part_hits[15];
    value = mission_stats.part_hits[13];
    postmission_format_number(screen, left + right + value + last, 11);
    left = mission_stats.part_hits[8];
    right = mission_stats.part_hits[10];
    last = mission_stats.part_hits[14];
    value = mission_stats.part_hits[12];
    postmission_format_number(screen, left + right + value + last, 12);
    left = mission_stats.part_hits[5];
    right = mission_stats.part_hits[1];
    value = left + right;
    postmission_format_number(screen, value, 13);
    left = mission_stats.part_hits[4];
    right = mission_stats.part_hits[0];
    value = left + right;
    postmission_format_number(screen, value, 14);
}

/* full shell MIPS and Ghidra baseline: 57 words */
void postmission_init_stat_packets(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x800740C0, "SHELL.BIN");
    shell_init_stat_grid(screen->statistics);
    postmission_layout_stat_frame(screen, 0);
    postmission_layout_stat_frame(screen, 1);
}

/* full shell MIPS and Ghidra baseline: 47 words */
void postmission_layout_stat_frame(SCREEN_STATE *screen, uint32 frame)
{
    static const struct { uint32 x, y; } positions[15] = {
        {285, 61}, {371, 61}, {288, 71}, {224, 81},
        {167, 91}, {280, 110}, {347, 121}, {319, 132},
        {125, 159}, {134, 169}, {134, 178}, {165, 188},
        {175, 198}, {333, 187}, {344, 198},
    };
    FUNCTION_MARKER(0x800741A4, "SHELL.BIN");
    for (uint32 row = 0; row < 15; ++row) {
        postmission_layout_digits(screen, row, frame, positions[row].x, positions[row].y);
    }
}

/* full shell MIPS and Ghidra baseline: 179 words */
void postmission_layout_digits(SCREEN_STATE *screen, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80074260, "SHELL.BIN");
    shell_layout_stat_row(screen, "m_pmeval_dummy_numbers", row, frame, x, y);
}
