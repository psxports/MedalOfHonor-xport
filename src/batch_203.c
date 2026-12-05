#include "batch.h"

uint32 level2p_sub_8007774C(uint32 owner, uint32 flags)
{
    uint32 value;

    FUNCTION_MARKER(0x8007774C, "LEVEL2P.BIN");
    if ((flags & 0x35) != 0) {
        if ((flags & 1) != 0) {
            value = level2p_sub_8005A3E4(3, owner);
            if ((value & 2) != 0) {
                value = r_u32(owner + 0x38);
                w_u32(owner + 0x38, value | 2);
            }
            w_u32(owner + 0x218, 0);
            w_u32(owner + 0x21C, 0);
            w_u32(owner + 0x220, 0);
        } else if ((flags & 4) != 0) {
            w_u32(owner + 0x21C, 0);
        }
    }
    return 0;
}
