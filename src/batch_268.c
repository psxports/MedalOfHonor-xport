#include "batch.h"

uint32 subtract_float_bits(uint32 left, uint32 right)
{
    FUNCTION_MARKER(0x8001D3F0, "SLUS_009.74");
    return psx_float_bits(psx_float_value(left) - psx_float_value(right));
}
