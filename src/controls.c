#include "controls.h"

const uint8 level_axis_response[128] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 10, 10, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 52, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 78, 80, 82, 84, 86, 88, 90, 94, 98, 102, 106, 110, 114, 118, 122, 126, 130, 134, 138, 142, 146, 150, 160, 170, 180, 190, 200, 210, 220, 230, 240, 250, 255, 255,
};
LEVEL_INPUT level_input;

void reset_pad_bindings(void)
{
    FUNCTION_MARKER(0x80025A6C, "SLUS_009.74");
    psx_pad_bind_owner_packets(0, 0, 0, 0, 0, 0);
    psx_pad_bind_main_mode_commands(0, 0);
    PadInitDirect(0, 0);
    PadSetAct(0, 0, 0);
    PadSetAct(0x10, 0, 0);
}

uint32 control_mag(uint32 value)
{
    FUNCTION_MARKER(0x8001573C, "SLUS_009.74");
    return (sint32)value < 0 ? 0 - value : value;
}
