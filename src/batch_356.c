#include "batch.h"

/* full original 473-word MIPS and complete Ghidra used as the structural baseline */
uint32 sub_8008ABF8(uint32 x, uint32 y, uint32 width, uint32 height, uint32 fade_in, uint32 fade_out, sint32 duration, sint32 input_delay, uint32 brightness, uint32 fade_target, uint32 input_mask)
{
    FUNCTION_MARKER(0x8008ABF8, "LEVEL.BIN");
    return screen_fade_native(x, y, width, height, fade_in, fade_out, duration, input_delay, brightness, fade_target, input_mask, 0);
}
