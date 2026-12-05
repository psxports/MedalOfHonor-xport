#include "batch.h"
#include "psx.h"

void sub_8001FDB8(sint32 mode)
{
    FUNCTION_MARKER(0x8001FDB8, "SLUS_009.74");
    SsSetTickMode(mode);
}
