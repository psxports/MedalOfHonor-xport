#include "batch.h"

/* original: SLUS_009.74 0x8001efa8, 11 words */
void sub_8001EFA8(uint32 destination, uint32 source, uint32 words)
{
    uint32 index, value;

    FUNCTION_MARKER(0x8001EFA8u, "SLUS_009.74");
    for (index = 0u; index < words; ++index) {
        value = r_u32(source);
        source += 4u;
        w_u32(destination, value);
        destination += 4u;
    }
}
