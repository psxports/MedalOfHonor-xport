#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

uint32 sub_8001C698(uint32 callback)
{
    FUNCTION_MARKER(0x8001C698u, "SLUS_009.74");
    return spu_irq_callback_image_guest(callback, NULL);
}

uint32 sub_80022454(uint32 slot, uint32 callback)
{
    FUNCTION_MARKER(0x80022454u, "SLUS_009.74");
    return vsync_callback_image_guest(slot, callback, NULL);
}
