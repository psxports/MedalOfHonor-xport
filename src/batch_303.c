#include "batch.h"
#include "xport_trace.h"

uint32 sub_80026000(uint32 port)
{
    FUNCTION_MARKER(0x80026000u, "SLUS_009.74");
    return port & 0xF0u ? 0x800D0B94u : 0x800D0AA4u;
}
