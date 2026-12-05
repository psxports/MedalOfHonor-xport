#include "batch.h"

/* original sha256: 99dceb8e733b3f5fe8ad7e6273d57a930cfff6b1d32ced06649a8e2b2893fb3d */
void sub_80022600(void)
{
    uint32 callback;

    FUNCTION_MARKER(0x80022600, "SLUS_009.74");
    if (r_u32(0x800345BC) == 1)
    {
        callback = r_u32(0x800345B0);
        sub_8001D1B0(callback);
        callback = r_u32(0x800345B4);
        sub_8002AE48(callback);
        if (!CdControl(CdlPause, NULL, NULL))
            draft_fail_fast("Native CD pause rejected", 0x80022648);
    }
    w_u32(0x800345BC, 0);
}
