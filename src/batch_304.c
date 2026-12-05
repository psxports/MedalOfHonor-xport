#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

sint32 sub_8002C148(uint32 value)
{
    uint8 classification;
    uint32 character;
    FUNCTION_MARKER(0x8002C148u, "SLUS_009.74");
    classification = r_u8(0x8002F29Du + (value & 255u));
    if (classification & 4u)
        return (sint16)value - 48;
    if (classification & 3u)
    {
        character = (uint32)(sint32)(sint8)value;
        return sub_8001E2AC(character) - 87;
    }
    return 9999999;
}
