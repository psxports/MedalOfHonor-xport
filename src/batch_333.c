#include "batch.h"

/* original sha256: 309d5c8b4bb7eac862b88d15afadd891f0bff88a2855d43b1144179350947db3 */
uint32 sub_8001A8EC(void)
{
    uint32 status, record, command, parameters;
    sint32 count;

    FUNCTION_MARKER(0x8001A8EC, "SLUS_009.74");
    status = sub_80022E20(0);
    if (status != 1)
        return 1;

    count = r_s32(0x800CBC0C);
    if (count <= 0)
        return count;

    status = sub_80022E20(0);
    if (status != 1)
        return status;

    record = 0x800CBB44 + r_u32(0x800CBC08) * 24;
    if (!r_u32(record))
        return 0;

    command = r_u8(record + 4);
    parameters = r_u32(record + 12);
    return sub_80022D74(command, parameters);
}
