#include "batch.h"
#include "psx_spu.h"

/* original sha256: ce40576f759d63a6667b7d2694b4e6d3f3fe00e93aadaecffcdc8e6747da1c86 */
uint32 sub_8002C598(uint32 low_register, uint32 high_register)
{
    FUNCTION_MARKER(0x8002C598, "SLUS_009.74");

    uint32 high;
    uint32 low;
    if (!spu_mmio_read(0, 0x1F801C00 + (high_register << 1), 2, &high))
        xport_unimplemented_failfast();
    if (!spu_mmio_read(0, 0x1F801C00 + (low_register << 1), 2, &low))
        xport_unimplemented_failfast();
    return low | ((high & 0xFF) << 16);
}
