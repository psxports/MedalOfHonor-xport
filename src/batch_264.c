#include "batch.h"

void sub_80019350(uint32 interrupt)
{
    FUNCTION_MARKER(0x80019350, "SLUS_009.74");
    if ((uint8)interrupt == 2)
        sdk_8002257C_ready_image_guest(0x80019384, -1, "SLUS_009.74");
}

void sub_80019710(uint32 mode)
{
    FUNCTION_MARKER(0x80019710, "SLUS_009.74");
    if (mode < 2) ds_read_recovery_mode_native(mode);
}
