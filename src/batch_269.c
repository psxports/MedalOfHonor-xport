#include "batch.h"
#include "psx_spu.h"

void sub_8001DB40(uint32 packet)
{
    void *native_packet;
    FUNCTION_MARKER(0x8001DB40, "SLUS_009.74");
    native_packet = psx_addr(packet, 8);
    if (!native_packet)
        xport_unimplemented_failfast();
    setLineF2(native_packet);
}

sint32 sub_8001DD50(sint32 mode)
{
    sint32 normalized;
    FUNCTION_MARKER(0x8001DD50, "SLUS_009.74");
    normalized = SpuSetTransferMode(mode);
    if (spu_transfer_failed())
        xport_unimplemented_failfast();
    return normalized;
}

uint32 sub_8001DF70(uint32 address)
{
    FUNCTION_MARKER(0x8001DF70, "SLUS_009.74");
    if (address > 0x7FFF8)
        return 0;
    return _spu_FsetRXXa(0xD2, address);
}
