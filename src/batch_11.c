#include "batch.h"
#include "psx.h"

void sub_800431EC(uint32 vector, uint32 pitch_output, uint32 heading_output)
{
    sint32 x, z, y, angle, length;
    uint32 first, third, sum;
    uint16 x_word, z_word;
    FUNCTION_MARKER(0x800431EC, "LEVEL.BIN");
    x = r_s16(vector); z = r_s16(vector + 4);
    angle = ratan2(x, z);
    w_u32(heading_output, (uint32)angle << 16);
    x_word = r_u16(vector); z_word = r_u16(vector + 4);
    xport_gte_write_data(9, x_word); xport_gte_write_data(10, angle); xport_gte_write_data(11, z_word);
    xport_gte_execute(0xA00428);
    first = xport_gte_read_data(25); (void)xport_gte_read_data(26); third = xport_gte_read_data(27);
    sum = first + third;
    /* retain the original sqrt call's lzcs side effect */
    xport_gte_write_data(30, sum);
    length = SquareRoot0((sint32)sum);
    y = r_s16(vector + 2); angle = ratan2(y, length);
    w_u32(pitch_output, 0u - ((uint32)angle << 16));
}
