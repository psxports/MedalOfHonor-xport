#include "batch.h"
#include "xport_trace.h"

uint32 sub_80019640(uint32 callback)
{
    FUNCTION_MARKER(0x80019640u, "SLUS_009.74");
    /* todo: resolve the active callback image through the existing SDK bridge */
    return ds_read_callback_image_guest(callback, NULL);
}
