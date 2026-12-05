#include "batch.h"

/* original SLUS_009.74:80019674 sha256 9a02db98fc8e23a27a9049d0a3ef9c59a5dcb4cbd1f8ebb5887c8d8d61213d79 */
uint32 sub_80019674(uint32 cleanup_mode)
{
    uint32 result = 1, callback;
    FUNCTION_MARKER(0x80019674, "SLUS_009.74");
    if (r_u32(0x8002E088) == 1)
    {
        if (cleanup_mode)
        {
            sdk_ds_stop_native();
            sdk_ds_command_queue_flush_native();
            sub_80022AC4();
            sub_80023BF8();
            sub_80022E64(9, 0);
        }
        else
            sub_8001AD98();
        result = r_u32(0x8002E074) & 1;
        if (result)
        {
            callback = r_u32(0x8002E07C);
            result = sub_8001D0F0(callback);
        }
    }
    w_u32(0x8002E088, 0);
    return result;
}
