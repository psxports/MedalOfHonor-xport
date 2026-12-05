#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

uint32 sub_80022664(uint32 value)
{
    uint32 previous;
    FUNCTION_MARKER(0x80022664u, "SLUS_009.74");
    previous = r_u32(0x800345B8u);
    w_u32(0x800345B8u, value);
    return previous;
}
