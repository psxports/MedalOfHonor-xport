#include "batch.h"
#include "psx_spu.h"

sint16 sub_8001FC28(sint16 mode)
{
    sint32 completed;
    FUNCTION_MARKER(0x8001FC28, "SLUS_009.74");
    completed = SpuIsTransferCompleted(mode);
    if (spu_transfer_failed())
        xport_unimplemented_failfast();
    return (sint16)completed;
}
