#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

PsxInterruptCallback sound_set_irq_callback(PsxInterruptCallback callback)
{
    PsxInterruptCallback previous;
    FUNCTION_MARKER(0x8001C698u, "SLUS_009.74");
    if (callback == spu_level_irq_callback_native)
        require_active_level(1);
    else if (callback == spu_level2p_irq_callback_native)
        require_active_level(2);
    else if (callback)
        draft_fail_fast("Unsupported SPU interrupt callback", 9);
    previous = InterruptCallback(9, callback);
    if (previous && previous != spu_level_irq_callback_native &&
        previous != spu_level2p_irq_callback_native) {
        InterruptCallback(9, previous);
        draft_fail_fast("Unknown previous SPU interrupt callback", 9);
    }
    return previous;
}

uint32 sub_80022454(uint32 slot, uint32 callback)
{
    FUNCTION_MARKER(0x80022454u, "SLUS_009.74");
    return vsync_callback_image_guest(slot, callback, NULL);
}
