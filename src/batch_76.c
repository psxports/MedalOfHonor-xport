#include "batch.h"

void sub_8005CAAC(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005CAAC, "LEVEL.BIN");
    current = level_sub_8005CBA8(field, owner);
    sub_8005C97C(owner, field, value ^ current);
}

void sub_8005CB54(uint32 owner, uint32 field, uint32 value)
{
    uint32 current;
    FUNCTION_MARKER(0x8005CB54, "LEVEL.BIN");
    current = level_sub_8005CBA8(field, owner);
    sub_8005C97C(owner, field, value & current);
}
