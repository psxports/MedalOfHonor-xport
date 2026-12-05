#include "batch.h"

sint32 sub_8001FD18(uint32 header, sint16 bank)
{
    FUNCTION_MARKER(0x8001FD18, "SLUS_009.74");
    return (sint16)sub_80029530(header, bank, 0x8001FD4C, 0);
}
