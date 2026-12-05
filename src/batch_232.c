#include "batch.h"

void level2p_sub_8006CCB8(uint32 owner)
{
    uint32 model, array, allocation;
    FUNCTION_MARKER(0x8006CCB8, "LEVEL2P.BIN");
    model = r_u32(owner + 0x100);
    if (model)
    {
        level2p_sub_800665BC(model, owner, 2);
        array = r_u32(owner + 0x304); allocation = r_u32(array + 0x3C);
        if (allocation) sub_80036E44(allocation);
    }
    else
    {
        array = r_u32(owner + 0x304); allocation = r_u32(array + 0x3C);
        if (allocation)
        {
            level2p_sub_800665BC(allocation, 0, 2);
            array = r_u32(owner + 0x304); allocation = r_u32(array + 0x3C);
            sub_80036E44(allocation);
        }
    }
    sub_800653D8(owner);
}

void level2p_sub_8006DEE4(uint32 owner)
{
    uint32 count;
    FUNCTION_MARKER(0x8006DEE4, "LEVEL2P.BIN");
    count = r_u32(0x8009A064);
    w_u32(0x8009A064, count - 1);
    sub_800653D8(owner);
}
