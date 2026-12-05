#include "batch.h"
#include "psx.h"
#include "psx_spu.h"
#include "xport_trace.h"

void sub_80021B80(sint32 mode)
{
    FUNCTION_MARKER(0x80021B80u, "SLUS_009.74");
    (void)spu_sequence_vm_initialize_device(mode != 0, spu_sequence_vm_dma);
}

void sub_8002A980(uint8 voices)
{
    FUNCTION_MARKER(0x8002A980u, "SLUS_009.74");
    (void)spu_sequence_vm_initialize(voices);
}
