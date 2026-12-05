#include "batch.h"

uint32 sub_800169FC(uint32 input, uint32 output)
{
    VECTOR vector;
    SVECTOR *destination;
    const sint16 *profile;
    FUNCTION_MARKER(0x800169FC, "SLUS_009.74");
    vector.vx = r_s32(input);
    vector.vy = r_s32(input + 4);
    vector.vz = r_s32(input + 8);
    vector.pad = 0;
    destination = psx_addr(output, 6);
    profile = psx_addr(0x8002DCBC, 512);
    if (!destination || !profile || (output & 1))
        draft_fail_fast("Invalid normalization binding", output);
    xport_gte_bind_normalization_profile(profile, -64, 256, 0);
    return VectorNormalS(&vector, destination);
}
