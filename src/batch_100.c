#include <string.h>
#include "batch.h"
#include "xport_trace.h"

void sub_80069ACC(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x80069ACC, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    if (value) sub_80052DA4(value);
}

void message_callback_80069B14_refs_native(XportMemoryRef packet_view)
{
    uint32 index, handle, value, owner, instance;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    value = r_u32(0x800AD264 + (index << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_80052F14(owner, instance, value);
}

void sub_80069B14(uint32 packet_view)
{
    FUNCTION_MARKER(0x80069B14, "LEVEL.BIN");
    message_callback_80069B14_refs_native(xport_guest_ref(packet_view));
}

void message_callback_80069B88_refs_native(XportMemoryRef packet_view)
{
    uint32 index, command, bank, sample, pitch, pitch_random, volume, volume_random;
    uint32 handle, owner, instance, result;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    w_u32(0x8009D5A8, index - 3);
    w_u32(0x8009D5A8, index - 4);
    w_u32(0x8009D5A8, index - 5);
    w_u32(0x8009D5A8, index - 6);
    w_u32(0x8009D5A8, index - 7);
    command = r_u32(0x800AD264 + (index << 3));
    bank = r_u32(0x800AD264 + ((index - 1) << 3));
    sample = r_u32(0x800AD264 + ((index - 2) << 3));
    pitch = r_u32(0x800AD264 + ((index - 3) << 3));
    pitch_random = r_u32(0x800AD264 + ((index - 4) << 3));
    volume = r_u32(0x800AD264 + ((index - 5) << 3));
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    volume_random = r_u32(0x800AD264 + ((index - 6) << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    result = sub_800533D4(owner, instance, command, bank, sample, pitch, pitch_random, volume, volume_random);
    if (command == 3) {
        index = r_u32(0x8009D5A8) + 1;
        w_u32(0x8009D5A8, index);
        w_u32(0x800AD264 + (index << 3), result);
    }
}

void sub_80069B88(uint32 packet_view)
{
    FUNCTION_MARKER(0x80069B88, "LEVEL.BIN");
    message_callback_80069B88_refs_native(xport_guest_ref(packet_view));
}

void sub_80069CC4(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x80069CC4, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    sub_80053444(value);
}

void message_callback_80069FC4_refs_native(XportMemoryRef packet_view)
{
    uint32 index, handle, value, owner, instance;
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    value = r_u32(0x800AD264 + (index << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) instance = r_u32(packet_view.guest_address + 0xC);
    else memcpy(&instance, (const uint8 *)packet_view.host_pointer + 0xC, sizeof(instance));
    sub_80053464(instance, owner, value);
}

void sub_80069FC4(uint32 packet_view)
{
    FUNCTION_MARKER(0x80069FC4, "LEVEL.BIN");
    message_callback_80069FC4_refs_native(xport_guest_ref(packet_view));
}
