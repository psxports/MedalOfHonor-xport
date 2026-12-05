#include "batch.h"

void sub_80065F34(uint32 owner, uint32 instance, uint32 property)
{
    uint32 object, link;
    FUNCTION_MARKER(0x80065F34, "LEVEL.BIN");
    if (instance) {
        object = r_u32(instance + 4);
    } else {
        if (!owner)
            return;
        link = r_u32(owner + 0x1C);
        object = r_u32(link + 4);
    }
    switch (r_u32(object + 0xC)) {
    case 1: sub_8006488C(object, property); break;
    case 2: sub_80064AE4(object, property); break;
    case 3: sub_80064EC8(object, property); break;
    case 4: sub_800654E8(object, property); break;
    case 5: sub_800658A0(object, property); break;
    case 6: sub_80065B24(object, property); break;
    }
}
