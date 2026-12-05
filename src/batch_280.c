#include "batch.h"

sint32 sub_8001A2B4(uint8 mode, uint32 position, uint8 command, uint32 callback, sint32 count)
{
    FUNCTION_MARKER(0x8001A2B4, "SLUS_009.74");
    return libds_read_request_native(mode, position, command, callback, count, 1);
}
