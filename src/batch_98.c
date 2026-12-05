#include <string.h>
#include "batch.h"
#include "xport_trace.h"

void message_callback_800698F0_refs_native(XportMemoryRef packet_view)
{
    uint32 index, handle, event, owner, instance;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    event = r_u32(0x800AD264 + (index << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_80066EA0(event, owner, instance, 0, 0);
}

void sub_800698F0(uint32 packet_view)
{
    FUNCTION_MARKER(0x800698F0, "LEVEL.BIN");
    message_callback_800698F0_refs_native(xport_guest_ref(packet_view));
}

void message_callback_80069968_refs_native(XportMemoryRef packet_view)
{
    uint32 index, selected, event, receiver = 0, handle, owner, instance;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 2);
    w_u32(0x8009D5A8, index - 3);
    selected = r_u32(0x800AD264 + ((index - 2) << 3));
    event = r_u32(0x800AD264 + (index << 3));
    if (selected) receiver = r_u32(selected + 0x1C);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_80066EA0(event, owner, instance, 0, receiver);
}

void sub_80069968(uint32 packet_view)
{
    FUNCTION_MARKER(0x80069968, "LEVEL.BIN");
    message_callback_80069968_refs_native(xport_guest_ref(packet_view));
}

void message_callback_80069A08_refs_native(XportMemoryRef packet_view)
{
    uint32 index, handle, flags, owner;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    flags = r_u32(0x800AD264 + (index << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    sub_800660F4(flags, owner);
}

void sub_80069A08(uint32 packet_view)
{
    FUNCTION_MARKER(0x80069A08, "LEVEL.BIN");
    message_callback_80069A08_refs_native(xport_guest_ref(packet_view));
}
