#include "batch.h"

uint32 sub_800476C4(uint32 object, uint32 other)
{
    SVECTOR normal;
    FUNCTION_MARKER(0x800476C4, "LEVEL.BIN");
    return level_contact_native_normal(object, other, &normal, 0) != 0;
}
