#include "psx_spu.h"
#include "batch.h"

uint32 sub_8001E4BC(void)
{
    FUNCTION_MARKER(0x8001E4BC, "SLUS_009.74");
    SsSetMono();
    return 1;
}

void sub_8001E4CC(void)
{
    FUNCTION_MARKER(0x8001E4CC, "SLUS_009.74");
    SsSetStereo();
}
