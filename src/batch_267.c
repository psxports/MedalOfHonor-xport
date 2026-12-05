#include "batch.h"
#include "psx_spu.h"

void sub_8001D120(sint32 voice, uint32 output)
{
    uint32 pitch;
    FUNCTION_MARKER(0x8001D120, "SLUS_009.74");
    if (voice < 0 || voice >= 24)
        xport_unimplemented_failfast();
    if (!spu_mmio_read(NULL, 0x1F801C04 + voice * 16, 2, &pitch))
        xport_unimplemented_failfast();
    w_u16(output, pitch);
}
