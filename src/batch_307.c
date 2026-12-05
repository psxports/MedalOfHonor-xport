#include "batch.h"
#include "psx.h"
#include "psx_spu.h"
#include "xport_trace.h"

sint32 sub_8001DD80(sint32 mode)
{
    uint32 control;
    FUNCTION_MARKER(0x8001DD80u, "SLUS_009.74");
    if (mode == 0 || mode == 3)
    {
        if (!spu_mmio_read(NULL, 0x1F801DAAu, 2u, &control) ||
            !spu_mmio_write(NULL, 0x1F801DAAu, 2u, control & ~0x40u, 3u) ||
            !spu_mmio_read(NULL, 0x1F801DAAu, 2u, &control))
            xport_unimplemented_failfast();
        if (control & 0x40u)
            return -1;
    }
    if (mode == 1 || mode == 3)
    {
        if (!spu_mmio_read(NULL, 0x1F801DAAu, 2u, &control) ||
            !spu_mmio_write(NULL, 0x1F801DAAu, 2u, control | 0x40u, 3u) ||
            !spu_mmio_read(NULL, 0x1F801DAAu, 2u, &control))
            xport_unimplemented_failfast();
        if (!(control & 0x40u))
            return -1;
    }
    return mode;
}
