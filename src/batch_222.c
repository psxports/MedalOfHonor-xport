#include "batch.h"

uint32 sub_8008B35C(uint32 width, uint32 height, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 fade_target)
{
    FUNCTION_MARKER(0x8008B35C, "LEVEL.BIN");
    return level_sub_8008ABF8(0, 0, width, height, 0, fade_out & 0xFF,
                            duration, input_delay, 0x80, fade_target & 0xFF, 0x800);
}
