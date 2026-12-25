#include "batch.h"
#include "psx_spu.h"

/* original: SLUS_009.74 0x8001a8dc, 4 words */
uint32 sub_8001A8DC(void)
{
    FUNCTION_MARKER(0x8001A8DCu, "SLUS_009.74");
    return r_u32(0x800CBC0Cu);
}

/* original: SLUS_009.74 0x8001df40, 9 words */
PsxInterruptCallback sound_set_transfer_callback(PsxInterruptCallback callback)
{
    PsxInterruptCallback previous;
    FUNCTION_MARKER(0x8001DF40u, "SLUS_009.74");
    if (callback == spu_level_transfer_callback_native)
        require_active_level(1);
    else if (callback == spu_level2p_transfer_callback_native)
        require_active_level(2);
    else if (callback)
        draft_fail_fast("Unsupported SPU transfer callback", 0);
    previous = SpuSetTransferCallback(callback);
    if (previous && previous != spu_level_transfer_callback_native &&
        previous != spu_level2p_transfer_callback_native) {
        SpuSetTransferCallback(previous);
        draft_fail_fast("Unknown previous SPU transfer callback", 0);
    }
    return previous;
}
