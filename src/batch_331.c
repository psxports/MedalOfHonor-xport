#include "batch.h"

/* original sha256: 18a40b30012f313faf84bd8ddae666dfe5bb8671b54106bfddcdf6e20640a779 */
uint32 sub_8001A658(uint32 request_id, uint32 result_buffer)
{
    uint32 index, attempt, record, first, second, third, fourth;
    FUNCTION_MARKER(0x8001A658, "SLUS_009.74");

    if (request_id == 0) {
        index = r_u32(0x800CBC94) - 1;
        if ((sint32)index < 0)
            index = 7;
        record = 0x800CBC14 + (index << 4);
        if (r_u32(record) == 0)
            return 6;
    } else {
        sub_80023CAC(0);
        index = r_u32(0x800CBC94);
        for (attempt = 0; attempt < 8; ++attempt) {
            if (r_u32(0x800CBC14 + (index << 4)) == request_id)
                break;
            index += 1;
            if ((sint32)index >= 8)
                index = 0;
        }
        if (attempt == 8) {
            index = r_u32(0x800CBC94);
            if ((sint32)request_id >= r_s32(0x800CBC14 + (index << 4)))
                return 0;
        }

        index = r_u32(0x800CBC94) - 1;
        if ((sint32)index < 0)
            index = 7;
        record = 0;
        for (attempt = 0; attempt < 8; ++attempt) {
            record = 0x800CBC14 + (index << 4);
            if (r_u32(record) == request_id)
                break;
            index -= 1;
            if ((sint32)index < 0)
                index = 7;
        }
        if (attempt == 8)
            return 6;
    }

    first = r_u32(record);
    second = r_u32(record + 4);
    third = r_u32(record + 8);
    w_u32(0x800CBB04, first);
    w_u32(0x800CBB08, second);
    w_u32(0x800CBB0C, third);
    fourth = r_u32(record + 12);
    w_u32(0x800CBB10, fourth);
    sub_80023C60(result_buffer, 0x800CBB09);
    return r_u8(0x800CBB08);
}
