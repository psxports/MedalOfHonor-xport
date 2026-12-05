#include "batch.h"

void sub_800203C8(uint32 attributes)
{
    const SpuVoiceAttr *native_attributes;
    FUNCTION_MARKER(0x800203C8, "SLUS_009.74");
    native_attributes = psx_addr(attributes, 64);
    if (!native_attributes || (attributes & 3))
        xport_unimplemented_failfast();
    SpuSetVoiceAttr(native_attributes);
    SpuSetKey(1, r_u32(attributes));
}
