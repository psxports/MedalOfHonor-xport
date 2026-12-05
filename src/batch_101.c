#include <string.h>
#include "batch.h"
#include "xport_trace.h"

void sub_80069D5C(void)
{
    uint32 index, first, second, third, result;
    FUNCTION_MARKER(0x80069D5C, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + ((index - 2) << 3));
    second = r_u32(0x800AD264 + ((index - 1) << 3));
    third = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 3);
    result = sub_800536F4(first, second, third);
    index = r_u32(0x8009D5A8) + 1;
    w_u32(0x8009D5A8, index);
    w_u32(0x800AD264 + (index << 3), result);
}

void sub_80069E44(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x80069E44, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    sub_8005380C(value);
}

void sub_80069E84(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x80069E84, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    sub_800538B0(value);
}

void sub_80069EC4(void)
{
    uint32 index, value, result;
    FUNCTION_MARKER(0x80069EC4, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    result = sub_8005394C(value);
    index = r_u32(0x8009D5A8) + 1;
    w_u32(0x8009D5A8, index);
    w_u32(0x800AD264 + (index << 3), result);
}

void sub_80069F2C(void)
{
    uint32 index, value;
    FUNCTION_MARKER(0x80069F2C, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    value = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 1);
    sub_8005390C(value);
}

void sub_8006A038(void)
{
    uint32 index, first, second, third, result;
    FUNCTION_MARKER(0x8006A038, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + ((index - 2) << 3));
    second = r_u32(0x800AD264 + ((index - 1) << 3));
    third = r_u32(0x800AD264 + (index << 3));
    w_u32(0x8009D5A8, index - 3);
    result = sub_8005351C(first, second, third);
    index = r_u32(0x8009D5A8) + 1;
    w_u32(0x8009D5A8, index);
    w_u32(0x800AD264 + (index << 3), result);
}

void sub_8006A0C8(void)
{
    uint32 index, category, left_instance, left_owner, right_instance, right_owner, result;
    FUNCTION_MARKER(0x8006A0C8, "LEVEL.BIN");
    index = r_u32(0x8009D5A8);
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    w_u32(0x8009D5A8, index - 3);
    w_u32(0x8009D5A8, index - 4);
    category = r_u32(0x800AD264 + (index << 3));
    left_instance = r_u32(0x800AD264 + ((index - 1) << 3));
    left_owner = r_u32(0x800AD264 + ((index - 2) << 3));
    right_instance = r_u32(0x800AD264 + ((index - 3) << 3));
    right_owner = r_u32(0x800AD264 + ((index - 4) << 3));
    w_u32(0x8009D5A8, index - 5);
    result = sub_8005359C(left_owner, left_instance, right_owner, right_instance, category);
    index = r_u32(0x8009D5A8) + 1;
    w_u32(0x8009D5A8, index);
    w_u32(0x800AD264 + (index << 3), result);
}

void message_callback_8006A184_refs_native(XportMemoryRef packet_view)
{
    uint32 index, handle, first, second, owner;
    index = r_u32(0x8009D5A8);
    if (packet_view.kind == XPORT_MEMORY_REF_GUEST) handle = r_u32(packet_view.guest_address);
    else memcpy(&handle, packet_view.host_pointer, sizeof(handle));
    w_u32(0x8009D5A8, index - 1);
    w_u32(0x8009D5A8, index - 2);
    first = r_u32(0x800AD264 + (index << 3));
    second = r_u32(0x800AD264 + ((index - 1) << 3));
    owner = handle ? r_u32(0x8009D678 + ((handle & 0xFFFF) << 2)) : 0;
    sub_800539C8(owner, first, second);
}

void sub_8006A184(uint32 packet_view)
{
    FUNCTION_MARKER(0x8006A184, "LEVEL.BIN");
    message_callback_8006A184_refs_native(xport_guest_ref(packet_view));
}
