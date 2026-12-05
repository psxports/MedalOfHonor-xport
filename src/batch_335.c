#include "batch.h"

/* original sha256: 1d430e34158698e039c743796682f54bbc2c0c5afb016fead1876b8369b14f59 */
sint32 sub_8002257C(uint32 callback, sint32 count)
{
    uint32 previous;

    FUNCTION_MARKER(0x8002257C, "SLUS_009.74");
    if (r_u32(0x800345BC) == 1)
        return 0;

    w_u32(0x8003459C, 0xFFFFFFFF);
    w_u32(0x800345A0, 0);
    w_u32(0x800345A8, 0);
    w_u32(0x800345A4, callback);
    w_u32(0x800345AC, count);
    previous = sub_8001D1B0(0x80022678);
    w_u32(0x800345B0, previous);
    previous = sub_8002AE48(0x80022954);
    w_u32(0x800345B4, previous);
    w_u32(0x800345BC, 1);
    return 1;
}

/* original sha256: f0d9d7d532386897fa1a593822b83cd5a2b5ff8ae422c819b7657efad4446a6e */
void sub_80022954(uint8 status, uint32 result)
{
    uint32 callback;

    FUNCTION_MARKER(0x80022954, "SLUS_009.74");
    if (!r_u32(0x800345B8) || !r_u32(0x800345BC))
        return;

    if (status == 2)
    {
        if (!sub_8001A8DC())
            sub_80022A0C();
        return;
    }

    callback = r_u32(0x800345B0);
    sub_8001D1B0(callback);
    callback = r_u32(0x800345B4);
    sub_8002AE48(callback);
    callback = r_u32(0x800345A4);
    w_u32(0x800345BC, 0);
    if (callback)
        ds_ready_callback_guest_native(callback, status, result, 0);
}
