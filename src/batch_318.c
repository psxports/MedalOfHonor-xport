#include "batch.h"
#include "psx_stream.h"

/* original sha256: fd5dc2d62cca80a5ad4b91160349a015dbaf39d629d9f542ffe5a49322119e2e */
void sub_80028A94(uint32 start, uint32 count)
{
    FUNCTION_MARKER(0x80028A94, "SLUS_009.74");

    StClearRingRangeNative(start, count);
}
