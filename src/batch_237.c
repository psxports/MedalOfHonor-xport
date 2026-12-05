#include "batch.h"

void level2p_sub_8006EDD0(uint32 owner)
{
    uint32 data;
    FUNCTION_MARKER(0x8006EDD0, "LEVEL2P.BIN");
    data = r_u32(owner + 0x388);
    w_u16(data + 0x504, 0x7FFF);
    level2p_sub_8006EBF4(owner);
}
