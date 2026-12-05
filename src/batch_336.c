#include "batch.h"

/* original sha256: 300545034f3ffc8febf093338de8e884ee7ea4338e68b247a29fe5a0de304fd5 */
sint32 sub_8001FD4C(sint32 bytes, sint16 bank)
{
    sint32 address;
    uint16 count;

    FUNCTION_MARKER(0x8001FD4C, "SLUS_009.74");
    address = SpuMalloc(bytes);
    if (address == -1)
    {
        w_u8(0x800D15C0 + bank, 0);
        sub_80029420(0);
        count = r_u16(0x800D15D4);
        w_u16(0x800D15D4, count - 1);
    }
    return address;
}
