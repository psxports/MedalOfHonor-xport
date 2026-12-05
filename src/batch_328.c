#include "batch.h"

/* original SLUS_009.74:80019B00 sha256 773c66be2abacc9c439b455168dbe955631831112880cb8cd3cc3dd8a64eb9f2 */
uint32 sub_80019B00(void)
{
    uint32 request, command, parameters;
    FUNCTION_MARKER(0x80019B00, "SLUS_009.74");
    if (sub_80022E20(0) != 1)
        return 0;
    request = 0x800CBB44 + r_u32(0x800CBC08) * 24;
    if (!r_u32(request))
        return 0;
    command = r_u8(request + 4);
    parameters = r_u32(request + 12);
    return sub_80022D74(command, parameters) != 0;
}
