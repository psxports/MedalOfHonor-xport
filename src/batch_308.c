#include "batch.h"
#include "psx.h"

void sound_set_tick_mode(sint32 mode)
{
    FUNCTION_MARKER(0x8001FDB8, "SLUS_009.74");
    SsSetTickMode(mode);
}
