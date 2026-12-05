#include "game_draft_signatures.h"
#include "psx.h"
#include "xport_trace.h"



uint32 sub_80016A70(uint32 x, uint32 y, uint32 z, uint32 output)
{
    VECTOR input;
    VECTOR *destination;
    const sint16 *profile;
    FUNCTION_MARKER(0x80016A70, "SLUS_009.74");
    input.vx = (sint32)x;
    input.vy = (sint32)y;
    input.vz = (sint32)z;
    input.pad = 0;
    destination = psx_addr(output, 12);
    profile = psx_addr(0x8002DCBC, 512);
    if (!destination || !profile || (output & 3))
        draft_fail_fast("Invalid normalization binding", output);
    xport_gte_bind_normalization_profile(profile, -64, 256, 0);
    return VectorNormal(&input, destination);
}
