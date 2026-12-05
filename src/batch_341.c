#include "batch.h"

/* original LEVEL.BIN sha256 9b74a471094977a419f96f27c4c8d52ef830b5be5adda917e9c5615d5ac5c808 */
/* semantic continuation receives values prepared before 0x8005FC28 */
uint32 sub_8005FC28(uint32 point, uint32 polygon, uint32 vertices, uint32 group, uint32 second_offset, sint32 x, uint32 first)
{
    uint32 second, third, normal;
    uint32 point_xy, first_xy, second_xy, third_xy, x_bits, z_bits;
    sint32 index2, normal_index, normal_y;
    sint32 z, first_x, second_x, third_x, maximum_x;
    sint32 first_z, second_z, third_z, minimum_z, maximum_z;
    FUNCTION_MARKER(0x8005FC28, "LEVEL.BIN");
    index2 = r_s16(polygon + 4);
    second = vertices + second_offset;
    third = vertices + ((uint32)index2 << 3);
    normal_index = r_s16(polygon + 6);
    normal = r_u32(group + 0x20) + ((uint32)normal_index << 3);
    normal_y = r_s16(normal + 2);
    z = r_s16(point + 4);
    if (normal_y > 0) return 0;
    first_x = r_s16(first);
    if (x < first_x) return 0;
    third_x = r_s16(third);
    second_x = r_s16(second);
    maximum_x = second_x < third_x ? third_x : second_x;
    if (maximum_x < x) return 0;
    second_z = r_s16(second + 4);
    first_z = r_s16(first + 4);
    third_z = r_s16(third + 4);
    minimum_z = first_z < second_z ? first_z : second_z;
    if (third_z < minimum_z) minimum_z = third_z;
    if (z < minimum_z) return 0;
    maximum_z = first_z < second_z ? second_z : first_z;
    if (maximum_z < third_z) maximum_z = third_z;
    if (maximum_z < z) return 0;
    point_xy = (uint16)x | ((uint32)(uint16)z << 16);
    x_bits = r_u16(first);
    z_bits = r_u16(first + 4);
    first_xy = x_bits | (z_bits << 16);
    x_bits = r_u16(second);
    z_bits = r_u16(second + 4);
    second_xy = x_bits | (z_bits << 16);
    xport_gte_write_data(12, first_xy);
    xport_gte_write_data(13, second_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    x_bits = r_u16(third);
    z_bits = r_u16(third + 4);
    third_xy = x_bits | (z_bits << 16);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, second_xy);
    xport_gte_write_data(13, third_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0) return 0;
    xport_gte_write_data(12, third_xy);
    xport_gte_write_data(13, first_xy);
    xport_gte_write_data(14, point_xy);
    xport_gte_execute(0x1400006);
    return (sint32)xport_gte_read_data(24) <= 0;
}
