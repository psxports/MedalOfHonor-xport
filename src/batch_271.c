#include "batch.h"

void sub_8001E5EC(uint32 matrix)
{
    MATRIX *native_matrix;
    FUNCTION_MARKER(0x8001E5EC, "SLUS_009.74");
    native_matrix = psx_addr(matrix, 20);
    if (!native_matrix || (matrix & 3))
        xport_unimplemented_failfast();
    SetRotMatrix(native_matrix);
}

sint32 sub_8001E61C(uint32 vector, uint32 screen, uint32 projection, uint32 flags)
{
    uint32 status;
    sint32 depth;
    FUNCTION_MARKER(0x8001E61C, "SLUS_009.74");
    xport_gte_write_data(0, r_u32(vector));
    xport_gte_write_data(1, r_u32(vector + 4));
    xport_gte_execute(0x180001);
    w_u32(screen, xport_gte_read_data(14));
    w_u32(projection, xport_gte_read_data(8));
    status = xport_gte_read_control(31);
    depth = (sint32)xport_gte_read_data(19);
    w_u32(flags, status);
    return depth >> 2;
}

sint8 sub_8001E64C(uint32 character)
{
    uint8 value = (uint8)character;
    FUNCTION_MARKER(0x8001E64C, "SLUS_009.74");
    if (r_u8(0x8002F29D + value) & 2)
        value -= 32;
    return (sint8)value;
}
