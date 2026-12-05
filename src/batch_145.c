#include "batch.h"
#include "xport_trace.h"
#include <string.h>

/* the original body contains only jr ra and nop */
void sub_80055A00(void)
{
    FUNCTION_MARKER(0x80055A00u, "SHELL.BIN");
}

void sub_80055A08(uint32 model, uint32 ordering)
{
    uint32 buffer = r_u8(0x8007BF90u);
    uint32 endpoints[24];
    uint32 i, packet;
    FUNCTION_MARKER(0x80055A08u, "SHELL.BIN");
    if (model == 0u || ordering == 0u) return;
    for (i = 0u; i < 24u; i += 4u) {
        uint32 source = 0x8003A628u + i * 4u;
        uint32 a = r_u32(source);
        uint32 b = r_u32(source + 4u);
        uint32 c = r_u32(source + 8u);
        uint32 d = r_u32(source + 12u);
        endpoints[i] = a;
        endpoints[i + 1u] = b;
        endpoints[i + 2u] = c;
        endpoints[i + 3u] = d;
    }
    packet = model + 0xC8u + buffer * 0xC0u;
    for (i = 0u; i < 12u; ++i, packet += 16u) {
        uint32 first = model + 0x88u + endpoints[i * 2u] * 8u;
        uint32 second = model + 0x88u + endpoints[i * 2u + 1u] * 8u;
        sint32 projection1, projection2, flags1, flags2;
        uint32 depth1 = RotTransPers(draft_guest_pointer(first, 8u),
            draft_guest_pointer(packet + 8u, 4u), &projection1, &flags1);
        uint32 depth2 = RotTransPers(draft_guest_pointer(second, 8u),
            draft_guest_pointer(packet + 12u, 4u), &projection2, &flags2);
        if (depth1 < 1249u && flags1 >= 0 && depth2 < 1249u && flags2 >= 0) {
            uint32 color, entry, header, previous;
            w_u8(packet + 3u, 3u);
            w_u8(packet + 7u, 0x40u);
            color = r_u8(0x8007BB48u);
            entry = ordering + (uint32)((sint32)(depth1 + depth2) >> 1) * 4u + 0x400u;
            w_u8(packet + 4u, color);
            color = r_u8(0x8007BB49u);
            w_u8(packet + 5u, color);
            color = r_u8(0x8007BB4Au);
            header = r_u32(packet);
            w_u8(packet + 6u, color);
            previous = r_u32(entry);
            w_u32(packet, (header & 0xFF000000u) | (previous & 0xFFFFFFu));
            previous = r_u32(entry);
            w_u32(entry, (previous & 0xFF000000u) | (packet & 0xFFFFFFu));
        }
    }
    {
        uint32 red = r_u8(0x8007BB48u);
        uint32 green, blue;
        w_u8(0x8007BB48u, red + 1u);
        green = r_u8(0x8007BB49u);
        blue = r_u8(0x8007BB4Au);
        w_u8(0x8007BB49u, green + 2u);
        w_u8(0x8007BB4Au, blue + 3u);
    }
}

uint32 sub_80055BFC(uint32 model)
{
    uint32 texture, packets, original, count, face, buffer;
    sint32 depth;
    sint16 x, y;
    uint16 clut, page;
    FUNCTION_MARKER(0x80055BFCu, "SHELL.BIN");
    if (model == 0u) return 0xFFFFFFFEu;
    if ((r_u32(model + 0x14u) & 0x3Fu) != 6u) return 0xFFFFFFFEu;
    texture = r_u32(model + 0x80u);
    packets = r_u32(model + 0x84u);
    texture = r_u32(texture);
    original = r_u32(model + 0x34u);
    depth = r_s32(texture);
    x = r_s16(texture + 4u);
    y = r_s16(texture + 6u);
    clut = r_u16(texture + 0x30u);
    page = GetTPage(depth, 1, x, y);
    count = r_u32(model + 0x38u);
    draft_missing_call(0x800154ECu, packets, original, count * 84u);
    for (face = 0u; (sint32)face < r_s32(model + 0x38u); ++face, packets += 84u) {
        for (buffer = 0u; buffer < 2u; ++buffer) {
            uint32 packet = packets + buffer * 32u;
            uint32 command = r_u8(packet + 7u);
            w_u16(packet + 0xEu, clut);
            w_u16(packet + 0x16u, page);
            w_u8(packet + 7u, command | 2u);
        }
    }
    return 0u;
}

static uint32 model_normal_uv(uint32 aligned, uint32 shift, uint32 mask)
{
    uint32 biased = aligned + 0x1000u;
    return ((biased << shift) & (mask - (biased << 4)) & mask) >> 17;
}

sint32 sub_80055CF8(uint32 model)
{
    MATRIX matrix;
    uint32 texture, width, shift, mask, i;
    FUNCTION_MARKER(0x80055CF8u, "SHELL.BIN");
    /* only native matrix padding is cleared; control4 consumes its low half */
    memset(&matrix, 0, sizeof(matrix));
    RotMatrix(draft_guest_pointer(model + 0x288u, 8u), &matrix);
    SetRotMatrix(&matrix);
    texture = r_u32(model + 0x80u);
    if (texture == 0u) return -9;
    texture = r_u32(texture);
    width = r_u32(texture + 0x20u);
    if (width == 32u) { shift = 9u; mask = 0xFFFFFFF0u; }
    else if (width == 64u) { shift = 10u; mask = 0xFFFFFFF0u; }
    else if (width == 128u) { shift = 11u; mask = 0xFFFFFF00u; }
    else { shift = 12u; mask = 0xFFFFFFF0u; }
    for (i = 0u; (sint32)i < r_s32(model + 0x7Cu); ++i) {
        uint16 components[3];
        uint32 axis, mac_x, mac_y, mac_z, u, base;
        for (axis = 0u; axis < 3u; ++axis) {
            uint32 source = r_u32(model + 0x78u);
            components[axis] = (uint16)(r_u16(source + i * 8u + axis * 2u) << 2);
        }
        xport_gte_write_data(0u, components[0] | ((uint32)components[1] << 16));
        xport_gte_write_data(1u, components[2]);
        xport_gte_execute(0x480012u);
        mac_x = xport_gte_read_data(25u);
        mac_y = xport_gte_read_data(26u);
        mac_z = xport_gte_read_data(27u);
        mac_x = (uint32)((sint32)mac_x >> 2) & 0xFFFFFFF0u;
        mac_y = (uint32)((sint32)mac_y >> 2) & 0xFFFFFFF0u;
        mac_z = (uint32)((sint32)mac_z >> 2) & 0xFFFFFFF0u;
        u = model_normal_uv(mac_x, shift, mask);
        base = r_u32(model + 0x74u);
        w_u8(base + i * 4u, u);
        u = model_normal_uv(mac_y, shift, mask);
        base = r_u32(model + 0x74u);
        w_u8(base + i * 4u + 1u, u);
    }
    return 0;
}
