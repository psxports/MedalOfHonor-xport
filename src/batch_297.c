#include "batch.h"

/* original: SLUS_009.74 0x8001a8dc, 4 words */
uint32 sub_8001A8DC(void)
{
    FUNCTION_MARKER(0x8001A8DCu, "SLUS_009.74");
    return r_u32(0x800CBC0Cu);
}

/* original: SLUS_009.74 0x8001df40, 9 words */
uint32 sub_8001DF40(uint32 callback)
{
    FUNCTION_MARKER(0x8001DF40u, "SLUS_009.74");
    /* todo: bind the existing SDK transfer owner through the guest callback bridge */
    return spu_transfer_callback_guest_native(callback);
}
