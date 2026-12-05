#include "batch.h"

/* originals and complete listing provenance: status/decomp-audits/families/object-utility-helpers.json */
void sub_8008DAA0(void)
{
    FUNCTION_MARKER(0x8008DAA0, "LEVEL.BIN");
}

void sub_8006D544(uint32 owner)
{
    FUNCTION_MARKER(0x8006D544, "LEVEL.BIN");
    /* original callee consumes none of the six argument carriers */

    sub_8008DAA0();
}

void sub_8006D788(uint32 owner)
{
    uint32 kind;
    FUNCTION_MARKER(0x8006D788, "LEVEL.BIN");
    kind = r_u32(owner + 8);
    if (kind == 0x1402) sub_80056AEC(owner);
    else if (kind == 0x1774) sub_80090938(owner);
}
