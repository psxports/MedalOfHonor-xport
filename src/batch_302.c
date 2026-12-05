#include "batch.h"
#include "psx.h"
#include "xport_trace.h"

sint32 sub_80022A0C(void)
{
    uint32 position;
    uint8 mode, command;
    CdlLOC *native_position;
    sint32 sector;
    FUNCTION_MARKER(0x80022A0Cu, "SLUS_009.74");
    sub_8001D1B0(0);
    position = sub_80022E48();
    native_position = psx_addr(position, sizeof(CdlLOC));
    if (!native_position)
        xport_unimplemented_failfast();
    sector = CdPosToInt(native_position);
    w_u32(0x8003459Cu, (uint32)sector);
    mode = sub_80022E38();
    position = sub_80022E48();
    command = sub_80022E54();
    return sub_8001A2B4(mode, position, command, 0x80022A84u, -1);
}

uint32 sub_80022A84(uint8 status)
{
    FUNCTION_MARKER(0x80022A84u, "SLUS_009.74");
    if (status == 2)
        return sub_8001D1B0(0x80022678u);
    return 2;
}

uint32 sub_80022AC4(void)
{
    uint32 result = 1;
    FUNCTION_MARKER(0x80022AC4u, "SLUS_009.74");
    if (r_u32(0x800345BCu) == 1)
    {
        sub_8001D1B0(r_u32(0x800345B0u));
        result = sub_8002AE48(r_u32(0x800345B4u));
    }
    w_u32(0x800345BCu, 0);
    return result;
}

uint32 sub_80022B1C(uint32 destination)
{
    uint32 source, value, upper_address, upper_lane, lower_lane;
    FUNCTION_MARKER(0x80022B1Cu, "SLUS_009.74");
    source = sub_80022E48();
    if (!destination)
        return source;
    // the fixed source is halfword aligned, with its upper half read first
    value = (uint32)r_u16(source + 2u) << 16;
    value |= r_u16(source);
    upper_address = destination + 3u;
    upper_lane = upper_address & 3u;
    w_masked_u32(upper_address & ~3u,
        value >> ((3u - upper_lane) * 8u),
        (1u << (upper_lane + 1u)) - 1u);
    lower_lane = destination & 3u;
    w_masked_u32(destination & ~3u,
        value << (lower_lane * 8u), (15u << lower_lane) & 15u);
    return destination;
}
