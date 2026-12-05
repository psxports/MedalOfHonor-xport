#include "batch.h"

/* original sha256: 45a3bbc25230440562ec0eeda2e161b2337132260f7f73d41f86b86237f952b6 */
uint32 sub_8001AA64(uint32 status, uint32 response)
{
    FUNCTION_MARKER(0x8001AA64, "SLUS_009.74");

    uint32 callback = r_u32(0x800D0A88u);

    if (callback != 0u)
        return draft_indirect_call(callback, status & 0xFFu, response);
    return 0u;
}
