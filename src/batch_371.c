#include "batch.h"

/* original SLUS setter, full three-word MIPS and Ghidra reviewed */
void sub_80027DBC(uint32 value)
{
    FUNCTION_MARKER(0x80027DBC, "SLUS_009.74");
    sdk_cd_scalar_352ec_native(value);
}
