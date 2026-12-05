#include "batch.h"

/* original SLUS_009.74:8001A848 sha256 3cd99f80ecb8338ee6ad869ae220ea38fd54cd564a363d090df16fa682f9400f */
uint32 sub_8001A848(uint32 result_buffer)
{
    uint32 response;
    FUNCTION_MARKER(0x8001A848, "SLUS_009.74");
    sub_80023CDC(0);
    if (r_u32(0x800CBB34) == 1)
        response = 0x800CBB34;
    else if (r_u32(0x800CBB24) == 1)
        response = 0x800CBB24;
    else
        return 0;
    w_u32(response, 0);
    sub_80023C60(result_buffer, response + 5);
    return r_u8(response + 4);
}
