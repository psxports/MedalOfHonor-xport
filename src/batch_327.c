#include "batch.h"

/* original SLUS_009.74:8001F28C sha256 eec5b6af5e3df85848892d0e49b71a23dcfc9da8cfc9f9b3091a6a8e7724b1ed */
sint32 sub_8001F28C(uint32 position, uint32 mode)
{
    uint32 previous_data_callback, previous_ds_callback;
    sint32 result;
    FUNCTION_MARKER(0x8001F28C, "SLUS_009.74");
    if (!(mode & 0x100))
        return sub_8001A2B4(mode & 255, position, 0x1B, 0, -1);
    w_u32(0x800D0D54, !(mode & 0x20));
    previous_data_callback = sub_8001D0F0(0x80028AD4);
    previous_ds_callback = sub_8001D1B0(0x8001F360);
    result = sub_8001A2B4(mode & 255, position, 0x1B, 0, -1);
    if (!result)
    {
        sub_8001D0F0(previous_data_callback);
        sub_8001D1B0(previous_ds_callback);
        return 0;
    }
    return result;
}
