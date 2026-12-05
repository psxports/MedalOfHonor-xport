#include "batch.h"

/* original sha256: 4aeba6f5aed4044983317d8f413884b592b5b56557146a1700d7833bb998f875 */
sint32 sub_80028F40(uint32 attributes)
{
    FUNCTION_MARKER(0x80028F40, "SLUS_009.74");

    SpuReverbAttr *native_attributes;

    if (attributes & 3u)
        xport_unimplemented_failfast();
    native_attributes = psx_addr(attributes, sizeof(*native_attributes));
    if (!native_attributes)
        xport_unimplemented_failfast();
    return SpuSetReverbModeParam(native_attributes);
}
