#include "batch.h"

void tsp_stream_load_refs_native(uint32 peer_overlay, XportMemoryRef filename, uint32 filename_bytes, uint32 index)
{
    uint32 buffer, data, format, bytes;
    sint32 frame;
    tsp_resource_register_native(peer_overlay, index, 0, 0, 1);
    buffer = r_u32((peer_overlay ? 0x8009532C : 0x8009904C) + index * 4);
    data = file_stream_begin_refs_native(peer_overlay, filename, filename_bytes, 0, 10000, buffer);
    bytes = data ? r_u32(r_u32(peer_overlay ? 0x8008FDF4 : 0x80093B14) + 4) : 0;
    tsp_resource_register_native(peer_overlay, index, data, bytes, 1);
    frame = r_s32(peer_overlay ? 0x800968E0 : 0x8009A5D8);
    w_u32((peer_overlay ? 0x80094C6C : 0x8009898C) + index * 256 + 16, data);
    w_u32(peer_overlay ? 0x800A94C8 : 0x800AA184, index);
    format = peer_overlay ? 0x8003D918 : 0x8003D610;
    if (filename.kind == XPORT_MEMORY_REF_GUEST)
        printf_guest_string_integer_guest(format, 44, filename.guest_address, frame);
    else
        printf_host_string_integer_guest(format, 44, (const char *)filename.host_pointer, filename_bytes, frame);
}

void level_sub_8008C718(uint32 filename, uint32 index)
{
    FUNCTION_MARKER(0x8008C718, "LEVEL.BIN");
    tsp_stream_load_refs_native(0, xport_guest_ref(filename), 0, index);
}

void level_sub_8008C798(uint32 index)
{
    uint32 material;
    sint32 id, frame;
    FUNCTION_MARKER(0x8008C798, "LEVEL.BIN");
    id = r_s32(0x80098970 + index * 4);
    frame = r_s32(0x8009A5D8);
    printf_integer_pair_guest(0x8003D63C, 45, id, frame);
    material = 0x8009898C + index * 256;
    if (!level_sub_8008C514(material, index))
        printf_no_arguments_guest(0x8003D66C, 19);
    level_sub_8006A96C(0x80098D8C + index * 176, material, 22, 0);
    w_u32(0x800AA184, 0xFFFFFFFF);
}
