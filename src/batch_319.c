#include "batch.h"
#include "psx_stream.h"

/* original sha256: 7f6ece0b96295c9617043d73413c7a0025550b1f2c41e02b8c46b70515588188 */
void sub_8001F46C(uint32 ring_address, uint32 ring_sectors)
{
    FUNCTION_MARKER(0x8001F46C, "SLUS_009.74");

    uint32 *ring;
    if (!ring_sectors)
    {
        StSetRing(0, 0);
        return;
    }
    if ((ring_address & 3) || ring_sectors > 0xFFFFFFFF / 2048)
        xport_unimplemented_failfast();
    ring = psx_addr(ring_address, ring_sectors * 2048);
    if (!ring)
        xport_unimplemented_failfast();
    StSetRing(ring, ring_sectors);
}

/* original sha256: c49d40301451c7ef785cae3d479cf888f3c1313dc808192aba0d451d51fe1692 */
void sub_80028EE0(void)
{
    FUNCTION_MARKER(0x80028EE0, "SLUS_009.74");

    StClearRing();
}
