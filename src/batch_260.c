#include "psx_spu.h"
#include "batch.h"

uint32 sound_set_mono(void)
{
    FUNCTION_MARKER(0x8001E4BC, "SLUS_009.74");
    SsSetMono();
    return 1;
}

void sound_set_stereo(void)
{
    FUNCTION_MARKER(0x8001E4CC, "SLUS_009.74");
    SsSetStereo();
}
