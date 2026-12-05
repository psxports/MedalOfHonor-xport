#include "batch.h"
#include <string.h>

void sub_80016168(uint32 packet)
{
    void *mapped;
    FUNCTION_MARKER(0x80016168, "SLUS_009.74");
    mapped = psx_addr(packet, 8);
    if (!mapped) draft_fail_fast("Invalid line packet", packet);
    setLineG2(mapped);
}

void sub_80016548(uint32 input, uint32 output, uint32 flags)
{
    FUNCTION_MARKER(0x80016548, "SLUS_009.74");
    gte_transform_refs_native(xport_guest_ref(input), xport_guest_ref(output), xport_guest_ref(flags));
}

void gte_transform_refs_native(XportMemoryRef input, XportMemoryRef output, XportMemoryRef flags)
{
    uint32 value;
    if (input.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(input.guest_address);
    else memcpy(&value, input.host_pointer, sizeof(value));
    xport_gte_write_data(0, value);
    if (input.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(input.guest_address + 4);
    else memcpy(&value, (const uint8 *)input.host_pointer + 4, sizeof(value));
    xport_gte_write_data(1, value);
    xport_gte_execute(0x480012);
    value = xport_gte_read_data(25);
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u32(output.guest_address, value);
    else memcpy(output.host_pointer, &value, sizeof(value));
    value = xport_gte_read_data(26);
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u32(output.guest_address + 4, value);
    else memcpy((uint8 *)output.host_pointer + 4, &value, sizeof(value));
    value = xport_gte_read_data(27);
    if (output.kind == XPORT_MEMORY_REF_GUEST) w_u32(output.guest_address + 8, value);
    else memcpy((uint8 *)output.host_pointer + 8, &value, sizeof(value));
    value = xport_gte_read_control(31);
    if (flags.kind == XPORT_MEMORY_REF_GUEST) w_u32(flags.guest_address, value);
    else memcpy(flags.host_pointer, &value, sizeof(value));
}
