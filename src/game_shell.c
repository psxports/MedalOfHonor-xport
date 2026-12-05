#include "game_shell_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern uint32 xport_bios_init_card(uint32 mode);
extern uint32 xport_bios_start_card(void);
static uint32 shell_names_equal(uint32 left, uint32 right);





uint32 shell_sub_80045260(uint32 bytes)
{
    uint32 pointer;
    FUNCTION_MARKER(0x80045260u, "SHELL.BIN");
    if (!r_u8(0x8007BFCF)) pointer = sub_80036BF0(bytes);
    else
    {
        uint32 base = r_u32(0x8007A290);
        uint32 used = r_u32(0x8007A288);
        uint32 adjusted = (sint32)bytes < 0 ? bytes + 3 : bytes;
        uint32 remainder = bytes - ((uint32)((sint32)adjusted >> 2) << 2);
        sint32 published_used, capacity;
        pointer = base + used;
        used += remainder ? bytes + 4 - remainder : bytes;
        w_u32(0x8007A288, used);
        published_used = r_s32(0x8007A288);
        capacity = r_s32(0x8007A28C);
        if (published_used >= capacity) return 0;
    }
    if (pointer) draft_missing_call(0x800158AC, pointer, (uint32)0, bytes);
    return pointer;
}

uint32 shell_sub_800451F0(uint32 bytes)
{
    uint32 pointer;
    FUNCTION_MARKER(0x800451F0u, "SHELL.BIN");
    w_u32(0x8007A288u, 0u);
    w_u32(0x8007A28Cu, bytes);
    pointer = shell_sub_80045260(bytes);
    w_u32(0x8007A290u, pointer);
    return pointer ? 0u : ~0u;
}

sint32 shell_sub_8003CFD8(uint32 bytes)
{
    uint32 pointer;
    FUNCTION_MARKER(0x8003CFD8u, "SHELL.BIN");
    if (r_u32(0x8007A228u)) return -8;
    pointer = shell_sub_80045260(bytes);
    if (!pointer) return -7;
    w_u32(0x8007A228u, pointer);
    w_u32(0x8007A22Cu, bytes);
    return 0;
}

uint32 shell_sub_8005F7A0(uint32 packet_count, uint32 secondary)
{
    uint32 pointer;
    FUNCTION_MARKER(0x8005F7A0, "SHELL.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
    draft_missing_call(0x800158AC, (uint32)0x8007BE5C, (uint32)0, (uint32)0x14C);
    pointer = sub_80036BF0(0x1800);
    w_u32(0x8007BED0, pointer);
    if (pointer == 0) return 0xFFFFFFFB;
    pointer = sub_80036BF0(0x1800);
    w_u32(0x8007BF48, pointer);
    if (pointer == 0) return 0xFFFFFFFB;
    if ((uint8)secondary != 0) {
        pointer = sub_80036BF0(0x1800);
        w_u32(0x8007BECC, pointer);
        if (pointer == 0) return 0xFFFFFFFB;
        pointer = sub_80036BF0(0x1800);
        w_u32(0x8007BF44, pointer);
        if (pointer == 0) return 0xFFFFFFFB;
    }
    if ((sint32)packet_count > 0) {
        pointer = sub_80036BF0(packet_count * 12);
        if (pointer == 0) return 0xFFFFFFFC;
        w_u32(0x8007BF9C, pointer);
        w_u32(0x8007BFA0, packet_count);
        w_u32(0x8007BFA4, 0);
        w_u8(0x8007BF98, 1);
    }
    SetDispMask(1);
    return 0;
}

uint32 shell_sub_8005F89C(uint32 mode, uint32 background, uint32 red, uint32 green, uint32 blue)
{
    uint32 width = 512, height = 240, value, pointer;
    FUNCTION_MARKER(0x8005F89C, "SHELL.BIN");
    if (mode >= 4) return 0xFFFFFFFE;
    if (mode == 0) width = 256;
    else if (mode == 1) width = 320;
    else if (mode == 2) {
        w_u8(0x8007BF7C, 1);
        w_u32(0x8007BF80, 5);
        w_u32(0x8007BF84, 8);
    } else {
        height = 256;
        w_u8(0x8007BF7C, 1);
        w_u32(0x8007BF80, 2);
        w_u32(0x8007BF84, 3);
    }
    w_u32(0x8007BF50, mode);
    SetDefDrawEnv((DRAWENV *)psx_addr(0x8007BE5C, sizeof(DRAWENV)), 0, 0, width, height);
    SetDefDrawEnv((DRAWENV *)psx_addr(0x8007BED4, sizeof(DRAWENV)), 0, height, width, height);
    SetDefDispEnv((DISPENV *)psx_addr(0x8007BEB8, sizeof(DISPENV)), 0, height, width, height);
    SetDefDispEnv((DISPENV *)psx_addr(0x8007BF30, sizeof(DISPENV)), 0, 0, width, height);
    w_u32(0x8007BF68, width - 1);
    w_u32(0x8007BF6C, height - 1);
    w_u32(0x8007BF58, width);
    w_u32(0x8007BF5C, height);
    w_u32(0x8007BF60, 0);
    w_u32(0x8007BF64, 0);
    w_u32(0x8007BF70, (width - 1) >> 1);
    w_u32(0x8007BF74, (height - 1) >> 1);
    if ((uint8)background != 0) {
        w_u8(0x8007BE74, 1);
        w_u8(0x8007BEEC, 1);
        w_u8(0x8007BEED, red);
        w_u8(0x8007BEEE, green);
        w_u8(0x8007BEEF, blue);
        w_u8(0x8007BE75, red);
        w_u8(0x8007BE76, green);
        w_u8(0x8007BE77, blue);
    } else {
        w_u8(0x8007BE74, 0);
        w_u8(0x8007BEEC, 0);
        w_u8(0x8007BF55, 0xFF);
        w_u8(0x8007BF56, 0xFF);
        w_u8(0x8007BF57, 0xFF);
    }
    w_u8(0x8007BF54, background);
    w_u32(0x8007BF4C, 0x8007BE5C);
    w_u8(0x8007BF90, 1);
    value = draft_missing_call(0x8001D590, width);
    value = draft_missing_call(0x8001D450, value, (uint32)0x3FDDB3D7);
    value = draft_missing_call(0x8001D450, value, (uint32)0x3F000000);
    value = draft_missing_call(0x8001E11C, value);
    w_u32(0x8007BF78, value);
    InitGeom();
    SetGeomOffset(width >> 1, height >> 1);
    SetGeomScreen((sint32)value);
    pointer = r_u32(0x8007BED0);
    ClearOTagR((uint32 *)psx_addr(pointer, 0x1800), 0x600);
    pointer = r_u32(0x8007BECC);
    if (pointer != 0) ClearOTagR((uint32 *)psx_addr(pointer, 0x1800), 0x600);
    return 0;
}













static void shell_loading_link_texture(uint32 state, uint32 offset)
{
    uint32 page = r_u8(0x8007BF90);
    uint32 frame = r_u32(0x8007BF4C);
    uint32 head = r_u32(frame + 0x74) + 12;
    uint32 packet = state + page * 40 + offset;
    uint32 packet_tag = r_u32(packet);
    uint32 head_tag = r_u32(head);
    w_u32(packet, (packet_tag & 0xFF000000) | (head_tag & 0xFFFFFF));
    frame = r_u32(0x8007BF4C);
    page = r_u8(0x8007BF90);
    head = r_u32(frame + 0x74) + 12;
    packet = state + page * 40 + offset;
    head_tag = r_u32(head);
    w_u32(head, (head_tag & 0xFF000000) | (packet & 0xFFFFFF));
}

void shell_sub_800619C0(uint32 state)
{
    uint32 frame, packet, head, packet_tag, head_tag, page, texture_page, command, index, count, payload, sync;
    uint8 alternate, queue_enabled, polygon_code;
    FUNCTION_MARKER(0x800619C0, "SHELL.BIN");
    alternate = !r_u8(0x8007BF90);
    w_u8(0x8007BF90, alternate);
    w_u32(0x8007BF4C, alternate ? 0x8007BED4 : 0x8007BE5C);
    frame = r_u32(0x8007BF4C);
    head = r_u32(frame + 0x74);
    ClearOTagR((uint32 *)psx_addr(head, 0x1800), 0x600);
    if (r_u8(0x8007BF91)) {
        frame = r_u32(0x8007BF4C);
        head = r_u32(frame + 0x70);
        if (head) ClearOTagR((uint32 *)psx_addr(head, 0x1800), 0x600);
    }
    if (r_u32(0x80039C5C) || !r_u8(0x8007C010) || r_u32(0x8007BFB0)) {
        shell_loading_link_texture(state, 0x1C);
        shell_loading_link_texture(state, 0x6C);
    }
    page = r_u8(0x8007BF90);
    w_u8(state + page * 8 + 0xBF, 1);
    page = r_u8(0x8007BF90);
    frame = r_u32(0x8007BF4C);
    packet = state + page * 8 + 0xC0;
    command = r_u8(frame + 0x16) ? 0xE1000200 : 0xE1000000;
    texture_page = r_u32(state + 0xFC);
    if (r_u8(frame + 0x17)) texture_page = (texture_page & 0x9FF) | 0x400;
    else texture_page &= 0x9FF;
    w_u32(packet, command | texture_page);
    page = r_u8(0x8007BF90);
    frame = r_u32(0x8007BF4C);
    head = r_u32(frame + 0x74) + 4;
    packet = state + page * 8 + 0xBC;
    packet_tag = r_u32(packet);
    head_tag = r_u32(head);
    w_u32(packet, (packet_tag & 0xFF000000) | (head_tag & 0xFFFFFF));
    frame = r_u32(0x8007BF4C);
    head = r_u32(frame + 0x74) + 4;
    page = r_u8(0x8007BF90);
    packet = state + page * 8 + 0xBC;
    head_tag = r_u32(head);
    w_u32(head, (head_tag & 0xFF000000) | (packet & 0xFFFFFF));
    w_u8(state + r_u8(0x8007BF90) * 24 + 0xCF, 5);
    w_u8(state + r_u8(0x8007BF90) * 24 + 0xD3, 0x28);
    packet = state + r_u8(0x8007BF90) * 24 + 0xCC;
    polygon_code = r_u8(packet + 7);
    w_u8(packet + 7, polygon_code | 2);
    packet = state + r_u8(0x8007BF90) * 24;
    w_u8(packet + 0xD0, r_u8(state + 0x14));
    packet = state + r_u8(0x8007BF90) * 24;
    w_u8(packet + 0xD1, r_u8(state + 0x15));
    packet = state + r_u8(0x8007BF90) * 24;
    w_u8(packet + 0xD2, r_u8(state + 0x16));
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xD4, 0);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xD6, 0);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xD8, 512);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xDA, 0);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xDC, 0);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xDE, 240);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xE0, 512);
    w_u16(state + r_u8(0x8007BF90) * 24 + 0xE2, 240);
    page = r_u8(0x8007BF90);
    frame = r_u32(0x8007BF4C);
    head = r_u32(frame + 0x74);
    packet = state + page * 24 + 0xCC;
    packet_tag = r_u32(packet);
    head_tag = r_u32(head);
    w_u32(packet, (packet_tag & 0xFF000000) | (head_tag & 0xFFFFFF));
    frame = r_u32(0x8007BF4C);
    page = r_u8(0x8007BF90);
    head = r_u32(frame + 0x74);
    packet = state + page * 24 + 0xCC;
    head_tag = r_u32(head);
    w_u32(head, (head_tag & 0xFF000000) | (packet & 0xFFFFFF));
    frame = r_u32(0x8007BF4C);
    sync = DrawSync(0);
    queue_enabled = r_u8(0x8007BF98);
    w_u32(0x8007BF88, sync);
    if (queue_enabled) {
        count = r_u32(0x8007BFA4);
        packet = r_u32(0x8007BF9C);
        index = 0;
        if ((sint32)count > 0) do {
            payload = r_u32(packet + 8);
            ++index;
            /* todo: bind original LoadImage to the shared SDK with a bounded payload */
            sub_8001704C(packet, payload);
            count = r_u32(0x8007BFA4);
            packet += 12;
        } while ((sint32)index < (sint32)count);
        w_u32(0x8007BFA4, 0);
    }
    sync = draft_missing_call(0x80015DB8, (uint32)2);
    w_u32(0x8007BF8C, sync);
    PutDispEnv((DISPENV *)psx_addr(frame + 0x5C, sizeof(DISPENV)));
    PutDrawEnv((DRAWENV *)psx_addr(frame, sizeof(DRAWENV)));
    head = r_u32(frame + 0x74);
    DrawOTag((uint32 *)psx_addr(head + 0x17FC, 4));
}

uint32 shell_sub_8005F580(uint32 filename, uint32 unused, uint32 work_buffer)
{
    uint32 resource;
    FUNCTION_MARKER(0x8005F580, "SHELL.BIN");
    resource = shell_sub_8003D078(filename, unused, 0, (uint8)work_buffer != 0);
    if (!resource) w_u32(0x8007BE50, (uint32)-3);
    else w_u32(resource + 0x44, resource + 0x48);
    return resource;
}

uint32 shell_resource_find(uint32 resource, uint32 name, uint32 *index)
{
    uint32 entry, item, relative;
    FUNCTION_MARKER(0x8005F614u, "SHELL.BIN");
    if (!resource || !name) { w_u32(0x8007BE50u, (uint32)-2); return 0u; }
    entry = r_u32(resource + 0x44u);
    for (item = 0u; (sint32)item < r_s32(resource + 0x40u); ++item, entry += 80u)
    {
        uint32 offset = 0u;
        sint32 comparison = entry ? 0 : -1;
        if (entry)
        {
            while (r_u8(entry + offset))
            {
                uint32 left = draft_missing_call(0x8001E2ACu,
                    (uint32)r_u8(entry + offset)) & 255u;
                uint32 right = draft_missing_call(0x8001E2ACu,
                    (uint32)r_u8(name + offset)) & 255u;
                if (left != right) { comparison = left > right ? 1 : -1; break; }
                ++offset;
            }
            if (r_u8(name + offset)) comparison = -1;
        }
        if (!comparison) {
            relative = r_u32(entry + 72u);
            *index = item;
            return resource + relative;
        }
    }
    w_u32(0x8007BE50u, 1u);
    return 0u;
}

static void shell_loading_images(uint32 resource_name, uint32 left_name, uint32 right_name)
{
    uint32 item[2], data, resource;
    item[0] = 0;
    resource = draft_missing_call(0x8005F580u, resource_name, 0u, 1u);
    data = shell_resource_find(resource, left_name, item);
    w_u32(0x8007C018u, draft_missing_call(0x8003D3A0u, data,
        r_u32(r_u32(resource + 0x44u) + item[0] * 80u + 0x44u), 8u));
    data = shell_resource_find(resource, right_name, item);
    w_u32(0x8007C01Cu, draft_missing_call(0x8003D3A0u, data,
        r_u32(r_u32(resource + 0x44u) + item[0] * 80u + 0x44u), 8u));
}

void shell_sub_8006118C(uint32 mode)
{
    uint32 index, packet, pointer, frame, page, flag, color_address;
    sint32 brightness;
    uint8 red, green, blue, alternate;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8006118C, "SHELL.BIN");
    if (!r_u8(0x8007BFF9)) {
        draft_missing_call(0x800158AC, (uint32)0x8007C010, (uint32)0, (uint32)0x100);
        flag = r_u32(0x80039C5C);
        w_u8(0x8007C010, 1);
        if (!flag) w_u32(0x8007C020, 30);
        for (index = 0; index < 4; ++index) {
            packet = 0x8007C02C + index * 40;
            w_u8(packet + 3, 9); w_u8(packet + 7, 0x2C);
            w_u8(packet + 12, 0); w_u8(packet + 13, 0);
            w_u8(packet + 20, 255); w_u8(packet + 21, 0);
            w_u8(packet + 28, 0); w_u8(packet + 29, 239);
            w_u8(packet + 36, 255); w_u8(packet + 37, 239);
            w_u8(packet + 4, 128); w_u8(packet + 5, 128); w_u8(packet + 6, 128);
        }
        for (index = 0; index < 4; ++index) {
            uint16 left = index < 2 ? 0 : 256, right = index < 2 ? 256 : 511;
            packet = 0x8007C02C + index * 40;
            w_u16(packet + 8, left); w_u16(packet + 10, 0);
            w_u16(packet + 16, right); w_u16(packet + 18, 0);
            w_u16(packet + 24, left); w_u16(packet + 26, 239);
            w_u16(packet + 32, right); w_u16(packet + 34, 239);
        }
        w_u8(0x8007BFF9, 1);
    }
    w_u32(0x8007C014, mode);
    switch (mode) {
    case 0:
        alternate = !r_u8(0x8007BF90);
        w_u8(0x8007BF90, alternate);
        w_u32(0x8007BF4C, alternate ? 0x8007BED4 : 0x8007BE5C);
        frame = r_u32(0x8007BF4C);
        pointer = r_u32(frame + 0x74);
        ClearOTagR((uint32 *)psx_addr(pointer, 0x1800), 0x600);
        if (r_u8(0x8007BF91)) {
            frame = r_u32(0x8007BF4C);
            pointer = r_u32(frame + 0x70);
            if (pointer) ClearOTagR((uint32 *)psx_addr(pointer, 0x1800), 0x600);
        }
        if (r_u32(0x80039C5C)) shell_loading_images(0x8003B044, 0x8003B060, 0x8003B07C);
        else if (!r_u8(0x8007C010)) {
            if (!r_u32(0x80038664) || r_u32(0x80038660) == 11)
                shell_loading_images(0x8003B098, 0x8003B0B4, 0x8003B0CC);
            else shell_loading_images(0x8003B0E4, 0x8003B100, 0x8003B118);
        } else if (r_u32(0x8007BFB0)) shell_loading_images(0x8003B130, 0x8003B14C, 0x8003B164);
        for (index = 0; index < 2; ++index) {
            pointer = r_u32(0x8007C018 + index * 4);
            if (!pointer) continue;
            pointer = r_u32(pointer);
            packet = 0x8007C02C + index * 80;
            w_u16(packet + 22, r_u16(pointer + 50));
            w_u16(packet + 14, r_u16(pointer + 48));
            w_u16(packet + 62, r_u16(pointer + 50));
            w_u16(packet + 54, r_u16(pointer + 48));
        }
        w_u32(0x8007C10C, GetTPage(0, 2, 0, 0));
        for (brightness = 128; brightness >= -16; brightness -= 21) {
            w_u8(0x8007C026, brightness); w_u8(0x8007C025, brightness); w_u8(0x8007C024, brightness);
            if (brightness <= 0) {
                w_u8(0x8007C026, 0); w_u8(0x8007C025, 0); w_u8(0x8007C024, 0);
            }
            shell_sub_800619C0(0x8007C010);
        }
        shell_sub_800619C0(0x8007C010);
        w_u32(0x8007C014, 1);
        break;
    case 1:
        page = GetTPage(0, 2, 0, 0);
        flag = r_u32(0x80039C5C);
        w_u32(0x8007C10C, page);
        if (!flag) {
            rectangle.x = 654; rectangle.y = 207;
            if (r_s32(0x8007C020) >= 242) w_u32(0x8007C020, 241);
            rectangle.h = 6;
            red = r_u8(0x8007BFD3); green = r_u8(0x8007BFD4); blue = r_u8(0x8007BFD5);
            rectangle.w = r_u16(0x8007C020);
            ClearImage(&rectangle, red, green, blue);
            DrawSync(0);
        }
        for (brightness = 0; brightness < 129; brightness += 21) {
            w_u8(0x8007C026, brightness); w_u8(0x8007C025, brightness); w_u8(0x8007C024, brightness);
            if (brightness >= 128) {
                w_u8(0x8007C026, 128); w_u8(0x8007C025, 128); w_u8(0x8007C024, 128);
            }
            shell_sub_800619C0(0x8007C010);
        }
        pointer = r_u32(0x8007C018);
        w_u32(0x8007C014, 2);
        draft_missing_call(0x8003D890, pointer);
        pointer = r_u32(0x8007C01C);
        draft_missing_call(0x8003D890, pointer);
        w_u32(0x8007C01C, 0); w_u32(0x8007C018, 0);
        rectangle.w = 512; rectangle.h = 512; rectangle.x = 0; rectangle.y = 0;
        ClearImage(&rectangle, 0, 0, 0); DrawSync(0);
        w_u32(0x8007C014, 2); w_u8(0x8007BE74, 1); w_u8(0x8007BEEC, 1);
        break;
    case 3:
    case 4:
        if (r_u32(0x80039C5C)) break;
        rectangle.x = 142; rectangle.y = 207;
        if (r_s32(0x8007C020) >= 242) w_u32(0x8007C020, 241);
        rectangle.h = 6;
        color_address = mode == 3 ? 0x8007BFD6 : 0x8007BFD3;
        red = r_u8(color_address); green = r_u8(color_address + 1); blue = r_u8(color_address + 2);
        rectangle.w = r_u16(0x8007C020);
        ClearImage(&rectangle, red, green, blue);
        red = r_u8(color_address); green = r_u8(color_address + 1); blue = r_u8(color_address + 2);
        rectangle.y = 447;
        ClearImage(&rectangle, red, green, blue);
        w_u32(0x8007C020, r_u32(0x8007C020) + (mode == 3 ? 24 : 30));
        DrawSync(0);
        break;
    }
    DrawSync(0);
}

void shell_sub_800767E0(uint32 data, uint32 texture)
{
    uint32 pixel_header = data + 8u, index;
    FUNCTION_MARKER(0x800767E0u, "SHELL.BIN");
    w_u32(texture, r_u32(data));
    if (r_u32(data) & 8u)
    {
        for (index = 0u; index < 8u; index += 2u) w_u16(texture + 16u + index, r_u16(data + 8u + index));
        w_u32(texture + 24u, data + 16u);
        pixel_header = data + 8u + (r_u32(data + 4u) & ~3u);
    }
    for (index = 0u; index < 8u; index += 2u) w_u16(texture + 4u + index, r_u16(pixel_header + index));
    w_u32(texture + 12u, pixel_header + 8u);
}

uint32 shell_sub_8003D500(uint32 list)
{
    uint32 texture, tail;
    FUNCTION_MARKER(0x8003D500u, "SHELL.BIN");
    if (!list) { w_u32(0x8007A23Cu, (uint32)-2); return 0u; }
    texture = shell_sub_80045260(72u);
    if (!texture) { w_u32(0x8007A23Cu, (uint32)-4); return 0u; }
    tail = r_u32(list + 4u);
    if (!tail) w_u32(list, texture);
    else w_u32(tail + 64u, texture);
    w_u32(texture + 60u, r_u32(list + 4u));
    w_u32(list + 4u, texture); w_u32(list + 8u, r_u32(list + 8u) + 1u);
    w_u32(texture + 68u, list);
    return texture;
}

sint32 shell_sub_8003D594(uint32 texture, uint32 flags, uint32 data)
{
    uint32 depth, blend, scale = 1u, index, colors, width, height, color;
    uint32 pixels, bytes, product;
    sint32 count, clut_x, clut_y;
    uint16 clut;
    sint32 x, y, u, v, right, bottom;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8003D594u, "SHELL.BIN");
    shell_sub_800767E0(data + 4u, texture);
    depth = r_u32(texture) & 7u;
    w_u32(texture + 40u, depth);
    blend = flags & 4u ? flags & 3u : 0u;
    w_u32(texture + 44u, flags & 4u ? blend : 8u);
    if (depth >= 5u) return -5;
    if (depth < 2u) w_u8(texture + 28u, 1u);
    else
    {
        width = r_u16(texture + 8u);
        w_u8(texture + 28u, 0u);
        w_u32(texture + 32u, width);
    }
    if (r_u8(texture + 28u)) {
        scale = depth == 1u ? 2u : 4u;
        count = depth == 1u ? 256 : 16;
        if (flags & 4u) {
            colors = r_u32(texture + 24u);
            for (index = 0u; (sint32)index < count; ++index) {
                color = r_u16(colors);
                if (color) color |= 0x8000u;
                w_u16(colors, color);
                colors += 2u;
            }
        }
        colors = r_u32(texture + 24u);
        clut_x = r_s16(texture + 16u);
        clut_y = r_s16(texture + 18u);
        /* missing SDK boundaries remain fail-fast: TODO original 256/16-color calls */
        clut = draft_missing_call(depth == 1u ? 0x8001E1CCu : 0x8001E23Cu,
            colors, (uint32)clut_x, (uint32)clut_y);
        width = r_u16(texture + 8u);
        w_u16(texture + 48u, clut);
        w_u32(texture + 32u, width * scale);
    }
    else
    {
        if (flags & 4u) {
            width = r_u16(texture + 8u);
            height = r_u16(texture + 10u);
            colors = r_u32(texture + 12u);
            count = (sint32)(width * height);
            for (index = 0u; (sint32)index < count; ++index) {
                color = r_u16(colors);
                if (color) color |= 0x8000u;
                w_u16(colors, color);
                colors += 2u;
            }
        }
    }
    rectangle.x = r_s16(texture + 4u);
    rectangle.y = r_s16(texture + 6u);
    width = r_u16(texture + 8u);
    height = r_u16(texture + 10u);
    rectangle.w = (sint16)width; rectangle.h = (sint16)height;
    pixels = r_u32(texture + 12u);
    bytes = width * height * 2u;
    LoadImagePSX(&rectangle, (uint32 *)draft_guest_pointer(pixels, bytes));
    DrawSync(0);
    x = r_s16(texture + 4u);
    y = r_s16(texture + 6u);
    w_u16(texture + 50u, GetTPage(depth, blend, x, y));
    y = r_s16(texture + 6u);
    height = r_u16(texture + 10u);
    w_u32(texture + 36u, height);
    v = y - (y / 256) * 256;
    bottom = (v & 255) + (sint32)height - 1;
    if (bottom > 255) bottom = 255;
    x = r_s16(texture + 4u);
    u = (sint32)scale * (sint16)(x - (x / 64) * 64);
    product = (uint32)u;
    width = r_u32(texture + 32u);
    right = (sint32)((product & 255u) + width - 1u);
    if (right > 255) right = 255;
    w_u8(texture + 52u, u); w_u8(texture + 53u, v);
    w_u8(texture + 54u, right); w_u8(texture + 55u, v);
    w_u8(texture + 56u, u); w_u8(texture + 57u, bottom);
    w_u8(texture + 58u, right); w_u8(texture + 59u, bottom);
    return 0;
}

uint32 shell_sub_8003D3E8(uint32 data, uint32 flags, uint32 bytes)
{
    uint32 list, texture, next, consumed, width, height, pixels;
    sint32 error;
    FUNCTION_MARKER(0x8003D3E8u, "SHELL.BIN");
    list = shell_sub_80045260(12u);
    if (!list) { w_u32(0x8007A23Cu, (uint32)-4); return 0u; }
    for (;;)
    {
        texture = shell_sub_8003D500(list);
        if (!texture) { w_u32(0x8007A23Cu, (uint32)-4); break; }
        error = shell_sub_8003D594(texture, (uint32)(sint32)(sint16)flags, data);
        if (error < 0) { w_u32(0x8007A23Cu, (uint32)error); break; }
        width = r_u16(texture + 8u);
        height = r_u16(texture + 10u);
        pixels = r_u32(texture + 12u);
        next = pixels + width * height * 2u;
        consumed = next - data;
        if ((sint32)consumed >= (sint32)bytes) return list;
        bytes -= consumed; data = next;
    }
    while (r_u32(list)) shell_sub_8003D8EC(r_u32(list));
    shell_sub_80045328(list);
    return 0u;
}

uint32 shell_sub_8003D3A0(uint32 data, uint32 bytes, uint32 flags)
{
    FUNCTION_MARKER(0x8003D3A0u, "SHELL.BIN");
    if (!data) { w_u32(0x8007A23Cu, (uint32)-2); return 0u; }
    return shell_sub_8003D3E8(data, (uint32)(sint32)(sint16)flags, bytes);
}

void shell_sub_80063834(uint8 volume)
{
    CdlATV attr;
    FUNCTION_MARKER(0x80063834, "SHELL.BIN");
    switch (r_u8(0x8007C368)) {
    case 0: volume = 0; break;
    case 1: volume -= 16; break;
    case 3: volume += 16; break;
    default: break;
    }
    memset(&attr, 0, sizeof(attr));
    attr.val0 = volume; attr.val1 = volume; attr.val2 = volume; attr.val3 = volume;
    CdMix(&attr);
}

void shell_sub_800637FC(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800637FC, "SHELL.BIN");
    for (index = 0; index < 16; ++index) {
        w_u32(0x8007C304 + index * 4, 0);
        w_u16(0x8007C344 + index * 2, 0xFFFF);
    }
}

uint16 shell_sub_8006377C(uint32 sample, uint32 programs, uint32 header)
{
    uint32 count = programs << 4, index = 0, tone = header + 0x824;
    FUNCTION_MARKER(0x8006377C, "SHELL.BIN");
    if ((sint32)count > 0) do {
        uint8 high = r_u8(tone + 0x13);
        uint8 low = r_u8(tone + 0x12);
        uint32 tone_sample = high * 256 + low;
        if (sample == tone_sample - 1) {
            uint32 pitch_address = 0x8007C110 + (r_u8(tone) + 4) * 2;
            uint16 pitch = r_u16(pitch_address);
            if (pitch < 0x1000) return r_u16(pitch_address);
            return 0x1000;
        }
        ++index;
        tone += 32;
    } while ((sint32)index < (sint32)count);
    return 0x800;
}

sint32 shell_sub_80063314(uint32 resource, uint32 slot)
{
    sint32 signed_slot = (sint16)slot;
    uint32 slot_words = (uint32)signed_slot * 4;
    uint32 slot_halves = (uint32)signed_slot * 2;
    uint32 bytes, header, index;
    sint16 bank, transferred;
    FUNCTION_MARKER(0x80063314, "SHELL.BIN");
    bytes = r_u16(resource + 0x12) * 512 + 0xa20;
    if (r_u32(0x8007C304 + slot_words)) goto release_resource;
    header = r_u32(0x8007C2C4 + slot_words);
    draft_missing_call(0x800154EC, header, resource, bytes);
    header = r_u32(0x8007C2C4 + slot_words);
    if (r_u32(header) != 0x56414270) goto release_resource;
    /* bounded SDK guest-to-native adapters pending; TODO: final integration */
    bank = vab_open_head_guest(header, bytes, -1);
    w_u16(0x8007C344 + slot_halves, bank);
    if (bank < 0) return bank;
    transferred = vab_transfer_body_guest(resource, bytes, bank);
    if (transferred != r_s16(0x8007C344 + slot_halves)) return -1;
    SsVabTransCompleted(1);
    w_u32(0x8007C284 + slot_words, r_u32(0x8007C2C4 + slot_words) + bytes - 512);
    w_u32(0x8007C244 + slot_words,
        draft_missing_call(0x80020218, (uint32)r_s16(0x8007C344 + slot_halves)));
    for (index = 0; index < 256; ++index) {
        uint32 programs = r_u16(header + 0x12);
        uint32 current_header = r_u32(0x8007C2C4 + slot_words);
        uint32 pitch = shell_sub_8006377C(index, programs, current_header);
        w_u16(0x8007C390 + slot_halves + index * 32, pitch);
    }
    w_u32(0x8007C304 + slot_words, 1);
    return bank;
release_resource:
    shell_sub_80045328(resource);
    return -1;
}

sint32 shell_sub_800638D4(uint32 resource, uint32 slot)
{
    sint32 signed_slot = (sint16)slot;
    uint32 header, bytes;
    FUNCTION_MARKER(0x800638D4, "SHELL.BIN");
    if (!resource) return -2;
    if ((uint32)signed_slot >= 16) return -2;
    bytes = r_u16(resource + 0x12) * 512 + 0xa20;
    header = sub_80036BF0(bytes);
    if (!header) return -4;
    w_u32(0x8007C2C4 + (uint32)signed_slot * 4, header);
    return (sint16)shell_sub_80063314(resource, (uint32)signed_slot);
}

void shell_sub_80045328(uint32 pointer)
{
    uint32 base;
    FUNCTION_MARKER(0x80045328, "SHELL.BIN");
    if (!pointer) {
        w_u32(0x8007A294, (uint32)-2);
        return;
    }
    base = r_u32(0x8007A290);
    if (!base || pointer < base || pointer >= base + r_u32(0x8007A288))
        sub_80036E44(pointer);
}

uint32 shell_sub_80062F70(uint32 resource)
{
    uint32 descriptor, slot;
    sint16 count;
    uint16 stored_count;
    sint32 bank;
    FUNCTION_MARKER(0x80062F70, "SHELL.BIN");
    count = r_s16(resource + 0x16);
    stored_count = r_u16(resource + 0x16);
    descriptor = shell_sub_80045260(count * 4 + 20);
    if (!descriptor) { w_u32(0x8007C218, -4); return 0; }
    w_u16(descriptor + 2, stored_count);
    w_u32(descriptor + 12, descriptor + 20);
    for (slot = 0; slot < 16 && !r_u8(0x8007C21C + slot); ++slot) {}
    if (slot < 16) {
        w_u16(descriptor, slot);
        bank = r_s16(descriptor);
        w_u8(descriptor + 16, 110); w_u8(descriptor + 17, 110);
        w_u32(descriptor + 4, 0x10000); w_u32(descriptor + 8, 0);
        if (shell_sub_800638D4(resource, bank) >= 0) return descriptor;
        w_u32(0x8007C218, -6);
    } else w_u32(0x8007C218, -5);
    shell_sub_80045328(descriptor);
    return 0;
}

uint32 shell_sub_8003BE58(void)
{
    uint32 animation;
    FUNCTION_MARKER(0x8003BE58, "SHELL.BIN");
    animation = shell_sub_80045260(0x70);
    if (!animation) w_u32(0x8007BA80, -3);
    return animation;
}

uint32 shell_sub_8003BEE8(uint32 animation, sint32 mode)
{
    uint32 frame, tail, index, coordinate;
    FUNCTION_MARKER(0x8003BEE8, "SHELL.BIN");
    if (!animation) { w_u32(0x8007A220, -2); return 0; }
    if (mode < 0) mode = 0;
    if (mode > 1) mode = 1;
    if (mode == 1) w_u8(animation + 0x60, 1);
    frame = shell_sub_80045260(0x350);
    if (!frame) { w_u32(0x8007A220, -3); return 0; }
    w_u32(frame + 0x18, 0x800000);
    w_u32(frame + 0x1C, 0x800000);
    w_u32(frame + 0x20, 0x800000);
    w_u32(frame + 0x124, 0x800000);
    w_u32(frame + 0x128, 0x800000);
    w_u32(frame + 0x12C, 0x800000);
    w_u32(frame + 0x118, r_u32(0x8007BF70) << 16);
    w_u32(frame + 0x11C, r_u32(0x8007BF74) << 16);
    w_u32(frame + 0x224, r_u32(0x8007BF70) << 16);
    coordinate = r_u32(0x8007BF74);
    w_u32(frame + 0x120, 0x10000000);
    w_u32(frame + 0x22C, 0x10000000);
    w_u32(frame + 0x10, mode);
    w_u32(frame + 0x228, coordinate << 16);
    tail = r_u32(animation + 0x44);
    if (!tail) {
        w_u32(animation + 0x48, frame);
        w_u32(animation + 0x40, frame);
    } else {
        w_u32(tail + 4, frame);
        tail = r_u32(animation + 0x44);
        w_u32(frame + 8, tail);
    }
    w_u32(animation + 0x44, frame);
    index = r_u32(animation + 0x4C);
    w_u32(animation + 0x4C, index + 1);
    w_u32(frame, index);
    w_u32(frame + 0xC, animation);
    return frame;
}

uint32 shell_sub_80048E98(void)
{
    uint32 screen, tail;
    FUNCTION_MARKER(0x80048E98u, "SHELL.BIN");
    screen = shell_sub_80045260(0x84);
    if (!screen) { w_u32(0x8007BA80u, (uint32)-3); return 0u; }
    tail = r_u32(0x8007BA70u);
    if (tail) { w_u32(tail + 0x80u, screen); w_u32(screen + 0x7Cu, tail); }
    else w_u32(0x8007BA6Cu, screen);
    w_u32(0x8007BA70u, screen); w_u32(0x8007BA74u, r_u32(0x8007BA74u) + 1u);
    return screen;
}

uint32 shell_sub_80048F14(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x80048F14, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0xBC);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0x24);
    if (tail) {
        w_u32(tail + 0xB4, element);
        tail = r_u32(owner + 0x24);
        w_u32(element + 0xB0, tail);
    } else {
        w_u32(owner + 0x1C, element);
        w_u32(owner + 0x20, element);
    }
    w_u32(owner + 0x24, element);
    count = r_u32(owner + 0x28);
    w_u32(owner + 0x28, count + 1);
    w_u32(element + 0x38, count);
    w_u32(element + 0xB8, owner);
    return element;
}

uint32 shell_sub_80048FB0(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x80048FB0, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0x94);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0x38);
    if (tail) {
        w_u32(tail + 0x88, element);
        tail = r_u32(owner + 0x38);
        w_u32(element + 0x84, tail);
    } else {
        w_u32(owner + 0x30, element);
        w_u32(owner + 0x34, element);
    }
    w_u32(owner + 0x38, element);
    count = r_u32(owner + 0x3C);
    w_u32(owner + 0x3C, count + 1);
    w_u32(element + 0x90, count);
    w_u32(element + 0x8C, owner);
    return element;
}

uint32 shell_sub_8004904C(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x8004904C, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0x8C);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0x68);
    if (tail) {
        w_u32(tail + 0x80, element);
        tail = r_u32(owner + 0x68);
        w_u32(element + 0x7C, tail);
    } else {
        w_u32(owner + 0x60, element);
        w_u32(owner + 0x64, element);
    }
    w_u32(owner + 0x68, element);
    w_u32(element + 0x84, owner);
    count = r_u32(owner + 0x6C);
    w_u32(element + 0x88, count);
    count = r_u32(owner + 0x6C);
    w_u32(owner + 0x6C, count + 1);
    return element;
}

uint32 shell_sub_800490F0(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x800490F0, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0xDC);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0x7C);
    if (tail) {
        w_u32(tail + 0xD0, element);
        tail = r_u32(owner + 0x7C);
        w_u32(element + 0xCC, tail);
    } else {
        w_u32(owner + 0x74, element);
        w_u32(owner + 0x78, element);
    }
    w_u32(owner + 0x7C, element);
    count = r_u32(owner + 0x80);
    w_u32(element + 0xD4, owner);
    w_u32(element + 0xD8, count);
    count = r_u32(owner + 0x80);
    w_u32(owner + 0x80, count + 1);
    return element;
}

uint32 shell_sub_80049190(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x80049190, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0x140);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0x94);
    if (tail) {
        w_u32(tail + 0x138, element);
        tail = r_u32(owner + 0x94);
        w_u32(element + 0x134, tail);
    } else {
        w_u32(owner + 0x8C, element);
        w_u32(owner + 0x90, element);
    }
    w_u32(owner + 0x94, element);
    count = r_u32(owner + 0x98);
    w_u32(element + 0x13C, owner);
    w_u32(element + 0x130, count);
    count = r_u32(owner + 0x98);
    w_u32(owner + 0x98, count + 1);
    return element;
}

uint32 shell_sub_80049230(uint32 owner)
{
    uint32 element, tail, count;
    FUNCTION_MARKER(0x80049230, "SHELL.BIN");
    if (!owner) { w_u32(0x8007BA80, (uint32)-2); return 0; }
    element = shell_sub_80045260(0x60);
    if (!element) { w_u32(0x8007BA80, (uint32)-3); return 0; }
    tail = r_u32(owner + 0xA8);
    if (tail) {
        w_u32(tail + 0x54, element);
        tail = r_u32(owner + 0xA8);
        w_u32(element + 0x50, tail);
    } else {
        w_u32(owner + 0xA0, element);
        w_u32(owner + 0xA4, element);
    }
    w_u32(owner + 0xA8, element);
    count = r_u32(owner + 0xAC);
    w_u32(element + 0x58, owner);
    w_u32(element + 0x5C, count);
    count = r_u32(owner + 0xAC);
    w_u32(owner + 0xAC, count + 1);
    return element;
}

static void shell_copy_string(uint32 destination, uint32 source)
{
    uint8 value;
    if (!destination || !source) return;
    do { value = r_u8(source++); w_u8(destination++, value); } while (value);
}

static void shell_copy_bytes(uint32 destination, uint32 source, uint32 bytes)
{
    memcpy(draft_guest_pointer(destination, bytes), draft_guest_pointer(source, bytes), bytes);
}

static void shell_layout_copy_block(uint32 destination, uint32 source)
{
    uint32 a, b, c, d, offset;
    for (offset = 0; offset < 32; offset += 16) {
        a = r_u32(source + offset);
        b = r_u32(source + offset + 4);
        c = r_u32(source + offset + 8);
        d = r_u32(source + offset + 12);
        w_u32(destination + offset, a);
        w_u32(destination + offset + 4, b);
        w_u32(destination + offset + 8, c);
        w_u32(destination + offset + 12, d);
    }
    a = r_u32(source + 32);
    b = r_u32(source + 36);
    c = r_u32(source + 40);
    w_u32(destination + 32, a);
    w_u32(destination + 36, b);
    w_u32(destination + 40, c);
}

uint32 shell_sub_80049E90(uint32 script, uint32 bytes)
{
    uint32 end = script + bytes, cursor = script, screen = 0, group = 0, animated = 0;
    uint32 type, object, index, length, value, a, b, c, d, destination, source, count;
    uint8 byte;
    sint32 priority;
    FUNCTION_MARKER(0x80049E90, "SHELL.BIN");
    do {
        type = r_u32(cursor);
        switch (type) {
        case 1:
            screen = shell_sub_80048E98();
            if (!screen) return -3;
            draft_missing_call(0x8001AD48, screen, cursor + 4);
            cursor += 32;
            group = 0;
            break;
        case 2:
            group = shell_sub_80048F14(screen);
            if (!group) return -3;
            draft_missing_call(0x8001AD48, group, cursor + 4);
            draft_missing_call(0x8001AD48, group + 0x1C, cursor + 0x20);
            priority = r_s32(cursor + 0x3C);
            w_u32(group + 0x54, priority);
            if (priority < 0) w_u32(group + 0x54, 0);
            if (r_s32(group + 0x54) >= 16) w_u32(group + 0x54, 15);
            cursor += 64;
            break;
        case 10:
            animated = shell_sub_80048FB0(screen);
            if (!animated) return -3;
            draft_missing_call(0x8001BE18, animated, 0x8003A2F0, cursor + 4);
            draft_missing_call(0x8001BE18, animated + 0x1C, 0x8003A2F0, cursor + 0x20);
            draft_missing_call(0x8001BE18, animated + 0x38, 0x8003A2F0, cursor + 0x3C);
            w_u32(animated + 0x54, r_u32(cursor + 0x58));
            w_u8(animated + 0x6D, r_u8(cursor + 0x5C));
            w_u8(animated + 0x6E, r_u8(cursor + 0x5D));
            a = r_u32(cursor + 0x60); b = r_u32(cursor + 0x64);
            c = r_u32(cursor + 0x68); d = r_u32(cursor + 0x6C);
            w_u32(animated + 0x70, a); w_u32(animated + 0x74, b);
            w_u32(animated + 0x78, c); w_u32(animated + 0x7C, d);
            w_u32(animated + 0x80, r_u32(cursor + 0x70));
            object = draft_missing_call(0x8003BE58);
            if (!object) return -3;
            w_u32(animated + 0x58, object);
            cursor += 116;
            break;
        case 11:
            if (!animated) return -6;
            a = r_u32(animated + 0x58);
            b = r_u32(cursor + 12);
            object = draft_missing_call(0x8003BEE8, a, b);
            if (!object) return -3;
            draft_missing_call(0x800154EC, object + 0x18, cursor + 0x10, (uint32)0x10C);
            draft_missing_call(0x800154EC, object + 0x124, cursor + 0x10, (uint32)0x10C);
            w_u32(object + 0x348, r_u32(cursor + 4));
            w_u32(object + 0x14, r_u32(cursor + 8));
            w_u32(object + 0x33C, r_u32(cursor + 0x11C));
            w_u32(object + 0x340, r_u32(cursor + 0x120));
            cursor += 292;
            break;
        case 5:
        case 12:
            group = shell_sub_80045260(188);
            if (!group) return -3;
            w_u32(screen + (type == 5 ? 0x40 : 0x44), group);
            cursor += 4;
            break;
        case 3:
        case 6:
            if (r_u8(cursor + 0x20)) {
                if (r_u32(group + 0x70)) return -8;
                object = shell_sub_80045260(220);
                if (!object) return -3;
                w_u32(group + 0x70, object);
            } else {
                object = shell_sub_800490F0(group);
                if (!object) return -3;
            }
            draft_missing_call(0x8001AD48, object, cursor + 4);
            for (index = 0; index < 4; ++index)
                w_u16(object + 0x2E + index * 2, r_u16(cursor + 0x24 + index * 4));
            if (type == 3) {
                w_u8(object + 0x36, r_u8(cursor + 0x34));
                w_u8(object + 0x37, r_u8(cursor + 0x35));
                byte = r_u8(cursor + 0x36);
                w_u16(object + 0x28, 0xFFFF);
                w_u16(object + 0x2A, 0xFFFF);
                w_u8(object + 0x2C, 0);
                w_u8(object + 0x38, byte);
                w_u32(object + 0xC8, r_u32(cursor + 0x38));
                w_u32(object + 0x90, r_u32(cursor + 0x3C));
                w_u32(object + 0x94, r_u32(cursor + 0x40));
                w_u32(object + 0xBC, r_u32(cursor + 0x44));
                w_u32(object + 0x98, r_u32(cursor + 0x3C));
                cursor += 72;
            } else {
                w_u8(object + 0x37, r_u8(cursor + 0x44));
                for (index = 0; index < 4; ++index)
                    w_u16(object + 0x24 + index * 2, r_u16(cursor + 0x34 + index * 4));
                byte = r_u8(cursor + 0x45);
                w_u8(object + 0x2C, 1);
                w_u8(object + 0x38, byte);
                w_u32(object + 0xC8, r_u32(cursor + 0x48));
                for (index = 0; index < 3; ++index)
                    w_u32(object + 0x90 + index * 4, r_u32(cursor + 0x4C));
                w_u32(object + 0xBC, 0xFFFFFFFF);
                cursor += 80;
            }
            break;
        case 4:
            if (r_u8(cursor + 0x20)) {
                if (r_u32(group + 0x5C)) return -8;
                object = shell_sub_80045260(140);
                if (!object) return -3;
                w_u32(group + 0x5C, object);
            } else {
                object = shell_sub_8004904C(group);
                if (!object) return -3;
            }
            draft_missing_call(0x8001AD48, object, cursor + 4);
            for (index = 0; index < 4; ++index)
                w_u32(object + 0x28 + index * 4, r_u32(cursor + 0x24 + index * 4));
            w_u32(object + 0x20, r_u32(cursor + 0x34));
            w_u32(object + 0x24, r_u32(cursor + 0x38));
            w_u32(object + 0x38, r_u32(cursor + 0x3C));
            w_u8(object + 0x3C, r_u8(cursor + 0x40));
            w_u8(object + 0x3D, r_u8(cursor + 0x41));
            w_u32(object + 0x78, r_u32(cursor + 0x44));
            for (index = 0; index < 3; ++index)
                w_u32(object + 0x40 + index * 4, r_u32(cursor + 0x48));
            w_u32(object + 0x6C, 0xFFFFFFFF);
            cursor += 76;
            break;
        case 8:
            if (r_u8(cursor + 4)) {
                if (r_u32(group + 0x88)) return -8;
                object = shell_sub_80045260(320);
                if (!object) return -3;
                w_u32(group + 0x88, object);
            } else {
                object = shell_sub_80049190(group);
                if (!object) return -3;
            }
            draft_missing_call(0x8001BE18, object, 0x8003A2F0, cursor + 7);
            draft_missing_call(0x8001BE18, object + 0x1C, 0x8003A2F0, cursor + 0x23);
            draft_missing_call(0x8001BE18, object + 0x110, 0x8003A2F0, cursor + 0xFC);
            w_u8(object + 0x48, r_u8(cursor + 4));
            w_u8(object + 0x49, r_u8(cursor + 5));
            w_u8(object + 0x4A, r_u8(cursor + 6));
            for (index = 0; index < 6; ++index)
                w_u32(object + 0x4C + index * 4, r_u32(cursor + 0x40 + index * 4));
            w_u32(object + 0x68, r_u32(cursor + 0x5C));
            w_u32(object + 0x64, r_u32(cursor + 0x58));
            w_u32(object + 0x6C, r_u32(cursor + 0x60));
            shell_layout_copy_block(object + 0x70, cursor + 0x64);
            shell_layout_copy_block(object + 0x9C, cursor + 0x90);
            w_u32(object + 0xC8, r_u32(cursor + 0xBC));
            w_u32(object + 0xCC, r_u32(cursor + 0xC0));
            w_u8(object + 0xD0, r_u8(cursor + 0xC4));
            for (index = 0; index < 4; ++index)
                w_u32(object + 0xD4 + index * 4, r_u32(cursor + 0xC8 + index * 4));
            for (index = 0; index < 3; ++index)
                w_u32(object + 0xE4 + index * 4, r_u32(cursor + 0xD8 + index * 4));
            for (index = 0; index < 3; ++index)
                w_u16(object + 0xF4 + index * 2, r_u16(cursor + 0xE4 + index * 2));
            for (index = 0; index < 4; ++index)
                w_u32(object + 0xFC + index * 4, r_u32(cursor + 0xEC + index * 4));
            cursor += 280;
            break;
        case 7:
            object = shell_sub_80049230(group);
            if (!object) return -3;
            draft_missing_call(0x8001BE18, object, 0x8003A2F0, cursor + 4);
            w_u32(object + 0x1C, r_u32(cursor + 0x20));
            w_u8(object + 0x20, r_u8(cursor + 0x24));
            cursor += 40;
            break;
        case 9:
            if (r_u32(screen + 0x48)) return -6;
            length = r_u32(cursor + 4) << 2;
            object = shell_sub_80045260(length + 8);
            if (!object) return -3;
            value = r_u32(cursor + 4);
            w_u32(object + 4, object + 8);
            w_u32(object, value);
            w_u32(cursor + 8, cursor + 12);
            w_u32(screen + 0x48, object);
            destination = r_u32(object + 4);
            count = r_u32(object);
            source = r_u32(cursor + 8);
            draft_missing_call(0x800154EC, destination, source, count << 2);
            cursor += length + 12;
            break;
        default:
            return -6;
        }
    } while (cursor < end);
    return 0;
}

uint32 shell_sub_80041790(void)
{
    char prefix[64];
    uint32 resource, index, script, bytes, screen, offset, left, right, equal, data, bank;
    FUNCTION_MARKER(0x80041790, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x80039FC0, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = r_u32(0x8007BA6C);
    while (screen)
    {
        memset(prefix, 0, sizeof(prefix));
        format_guest_string_native(prefix, sizeof(prefix), 0x80039FDC, 0x8002E168, screen);
        prefix[7] = 0;
        offset = 0;
        equal = 1;
        while (prefix[offset])
        {
            left = draft_missing_call(0x8001E2AC, (uint32)(uint8)prefix[offset]) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(0x80039FE0 + offset)) & 255;
            if (left != right)
            {
                equal = 0;
                break;
            }
            ++offset;
        }
        if (r_u8(0x80039FE0 + offset)) equal = 0;
        if (equal)
        {
            w_u32(screen + 0x60, 0x80041DF0);
            w_u32(screen + 0x64, 0x800429A0);
            w_u32(screen + 0x70, 0x80041E68);
            w_u32(screen + 0x5C, 0x800419E8);
            w_u32(screen + 0x6C, 0);
            w_u32(screen + 0x58, 0x80041E44);
            w_u8(screen + 0x74, 1);
            for (index = 1; index < 6; ++index)
                if (r_u32(screen + 0x5C + index * 4))
                    w_u8(screen + 0x74 + index, 1);
            data = shell_sub_80045260(4);
            if (!data) return (uint32)-1;
            bank = r_u32(0x8007BFB4);
            w_u32(data, bank);
            w_u32(screen + 0x50, data);
        }
        screen = r_u32(screen + 0x80);
    }
    return 0;
}

void shell_sub_8004DC40(void)
{
    uint32 index, mode, bank, volume, serial, flag;
    sint32 voice_volume;
    FUNCTION_MARKER(0x8004DC40, "SHELL.BIN");
    mode = r_u32(0x80038650);
    w_u8(0x8007C371, 0);
    w_u8(0x8007C370, mode == 0);
    mode = r_u32(0x80038650);
    if (mode == 2)
    {
        w_u8(0x8007C370, 1);
        w_u8(0x8007C371, 1);
    }
    volume = r_u32(0x80038654);
    bank = r_u32(0x8007BFB4);
    volume *= 21;
    w_u8(bank + 0x11, volume);
    w_u8(bank + 0x10, volume);
    serial = r_u8(0x8007C372);
    w_u16(0x8007C36E, volume & 255);
    draft_missing_call(0x8001E4DC, serial, serial);
    for (index = 0; index < 24; ++index)
    {
        flag = r_u8(0x8007C378 + index);
        if (flag)
            sub_8004E39C(index);
        else
        {
            voice_volume = r_s16(0x8007C36E);
            draft_missing_call(0x8001E42C, index,
                (uint32)voice_volume, (uint32)voice_volume);
        }
    }
    if (r_u8(0x8007C370))
        draft_missing_call(0x8001E4CC);
    else
        draft_missing_call(0x8001E4BC);
    flag = r_u8(0x8007C371);
    draft_missing_call(0x8001E52C, (uint32)(flag != 0));
}

void shell_sub_80040D10(void)
{
    uint32 target;
    FUNCTION_MARKER(0x80040D10u, "SHELL.BIN");
    if (!r_u32(0x8007A258u)) target = r_u32(0x8007A260u) ? 0x800386EAu : 0x800386E0u;
    else target = r_u32(0x8007A260u) ? 0x800386FFu : 0x800386F5u;
    w_u32(0x8007A264u, target);
    target = r_u32(0x8007A264u);
    w_u8(target + 1u, 128u);
    w_u8(target, 128u);
    w_u8(target + 2u, 0u);
    w_u8(target + 3u, 0u);
    w_u8(target + 4u, 255u);
    w_u8(target + 5u, 0u);
    w_u8(target + 6u, 255u);
    w_u8(target + 7u, 255u);
    w_u8(target + 8u, 0u);
    w_u8(target + 9u, 255u);
}

void shell_sub_8005D590(void)

{
  uint8 bVar1;
  uint8 cVar2;
  uint8 cVar3;
  uint8 cVar4;
  uint8 cVar5;
  uint8 cVar6;
  uint8 cVar7;
  uint8 cVar8;
  uint8 cVar9;
  uint8 cVar10;
  uint8 cVar11;
  uint8 cVar12;
  uint8 cVar13;
  uint8 cVar14;
  uint8 cVar15;
  uint8 cVar16;
  uint8 cVar17;
  uint8 cVar18;
  uint8 cVar19;
  uint8 cVar20;
  uint8 cVar21;
  uint8 cVar22;
  uint8 cVar23;
  uint8 cVar24;
  uint8 cVar25;
  uint8 cVar26;
  uint8 cVar27;
  uint8 cVar28;
  uint8 cVar29;
  uint8 cVar30;
  uint32 uVar31;
  uint32 uVar32;
  
  if ((*(uint8 *)draft_guest_pointer(0x8007BDF8u, 1u)) == '\0') {
    (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) = ~(uint32)(((uint32)(*(uint8 *)draft_guest_pointer(0x8007BDFAu, 1u)) << 8u) | (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDFBu, 1u)));
    shell_sub_8005F3A4(0);
    (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDFEu, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCC9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDFFu, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCCAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDFCu, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCCBu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDFDu, 1u));
  }
  else {
    (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) = 0;
    (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) = 3;
  }
  if ((*(uint8 *)draft_guest_pointer(0x8007BE20u, 1u)) == '\0') {
    (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) = ~(uint32)(((uint32)(*(uint8 *)draft_guest_pointer(0x8007BE22u, 1u)) << 8u) | (uint32)(*(uint8 *)draft_guest_pointer(0x8007BE23u, 1u)));
    shell_sub_8005F3A4(1);
    (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BE26u, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCCDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BE27u, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCCEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BE24u, 1u));
    (*(uint8 *)draft_guest_pointer(0x8007BCCFu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BE25u, 1u));
  }
  else {
    (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) = 0;
    (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) = 3;
  }
  cVar28 = (*(uint8 *)draft_guest_pointer(0x8007BD98u, 1u));
  cVar27 = (*(uint8 *)draft_guest_pointer(0x8007BD94u, 1u));
  cVar26 = (*(uint8 *)draft_guest_pointer(0x8007BD90u, 1u));
  cVar25 = (*(uint8 *)draft_guest_pointer(0x8007BD8Cu, 1u));
  cVar24 = (*(uint8 *)draft_guest_pointer(0x8007BD88u, 1u));
  cVar23 = (*(uint8 *)draft_guest_pointer(0x8007BD84u, 1u));
  cVar22 = (*(uint8 *)draft_guest_pointer(0x8007BD80u, 1u));
  cVar21 = (*(uint8 *)draft_guest_pointer(0x8007BD7Cu, 1u));
  cVar20 = (*(uint8 *)draft_guest_pointer(0x8007BD78u, 1u));
  cVar19 = (*(uint8 *)draft_guest_pointer(0x8007BD74u, 1u));
  cVar18 = (*(uint8 *)draft_guest_pointer(0x8007BD70u, 1u));
  cVar17 = (*(uint8 *)draft_guest_pointer(0x8007BD6Cu, 1u));
  cVar16 = (*(uint8 *)draft_guest_pointer(0x8007BD68u, 1u));
  cVar15 = (*(uint8 *)draft_guest_pointer(0x8007BD64u, 1u));
  cVar14 = (*(uint8 *)draft_guest_pointer(0x8007BD10u, 1u));
  cVar13 = (*(uint8 *)draft_guest_pointer(0x8007BD0Cu, 1u));
  cVar12 = (*(uint8 *)draft_guest_pointer(0x8007BD08u, 1u));
  cVar11 = (*(uint8 *)draft_guest_pointer(0x8007BD04u, 1u));
  cVar10 = (*(uint8 *)draft_guest_pointer(0x8007BD00u, 1u));
  cVar9 = (*(uint8 *)draft_guest_pointer(0x8007BCFCu, 1u));
  cVar8 = (*(uint8 *)draft_guest_pointer(0x8007BCF8u, 1u));
  cVar7 = (*(uint8 *)draft_guest_pointer(0x8007BCF4u, 1u));
  cVar6 = (*(uint8 *)draft_guest_pointer(0x8007BCF0u, 1u));
  cVar5 = (*(uint8 *)draft_guest_pointer(0x8007BCECu, 1u));
  cVar4 = (*(uint8 *)draft_guest_pointer(0x8007BCE8u, 1u));
  cVar3 = (*(uint8 *)draft_guest_pointer(0x8007BCE4u, 1u));
  cVar2 = (*(uint8 *)draft_guest_pointer(0x8007BCE0u, 1u));
  cVar30 = (*(uint8 *)draft_guest_pointer(0x8007BCDCu, 1u));
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD24u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 0xf & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD25u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD24u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD24u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD26u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD26u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD26u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD27u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD28u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 0xd & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD29u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD28u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD28u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD2Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD2Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD2Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD2Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD2Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD2Cu, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar29 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)))) {
    cVar29 = '\0';
  }
  bVar1 = cVar29 != (*(uint8 *)draft_guest_pointer(0x8007BD2Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD2Cu, 1u)) = cVar29;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD2Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD2Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD2Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD2Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD31u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD30u, 1u));
  if (((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) {
    cVar29 = '\0';
  }
  else {
    cVar29 = '\0';
    if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u))) {
      cVar29 = '\x01';
    }
  }
  bVar1 = cVar29 != (*(uint8 *)draft_guest_pointer(0x8007BD30u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD30u, 1u)) = cVar29;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD32u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD32u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD32u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD33u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD34u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 6 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD35u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD34u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD34u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD36u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD36u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD36u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD37u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD38u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 4 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD39u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD38u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD38u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD3Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD3Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD3Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD3Bu, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD3Cu, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 0xb & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD3Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD3Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD3Cu, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD3Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD3Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD3Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD3Fu, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BD40u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) >> 8 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BD41u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD40u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD40u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD42u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD42u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD42u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD43u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDCCu, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 0xf & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDCDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDCCu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDCCu, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDCEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDCEu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDCEu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDCFu, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDD0u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 0xd & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDD1u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDD0u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDD0u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDD2u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDD2u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDD2u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDD3u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BDD5u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDD4u, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) || (cVar29 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u)))) {
    cVar29 = '\0';
  }
  bVar1 = cVar29 != (*(uint8 *)draft_guest_pointer(0x8007BDD4u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDD4u, 1u)) = cVar29;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDD6u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDD6u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDD6u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDD7u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BDD9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDD8u, 1u));
  if (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) {
    cVar29 = '\0';
  }
  else {
    cVar29 = '\0';
    if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u))) {
      cVar29 = '\x01';
    }
  }
  bVar1 = cVar29 != (*(uint8 *)draft_guest_pointer(0x8007BDD8u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDD8u, 1u)) = cVar29;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDDAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDDAu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDDAu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDDBu, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDDCu, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 6 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDDDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDDCu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDDCu, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDDEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDDEu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDDEu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDDFu, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDE0u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 4 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDE1u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDE0u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDE0u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDE2u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDE2u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDE2u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDE3u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDE4u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 0xb & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDE5u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDE4u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDE4u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDE6u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDE6u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDE6u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDE7u, 1u)) = 0;
    }
  }
  uVar32 = (uint32)(*(uint8 *)draft_guest_pointer(0x8007BDE8u, 1u));
  uVar31 = (*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) >> 8 & 1;
  (*(uint8 *)draft_guest_pointer(0x8007BDE9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDE8u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDE8u, 1u)) = (uint8)uVar31;
  if (uVar31 != uVar32) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDEAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDEAu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDEAu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDEBu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCDDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCDCu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCDCu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x1000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x1000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCDCu, 1u)) = '\x01';
  }
  if (cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BCDCu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCDEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCDEu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCDEu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCDFu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD65u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD64u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD64u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x1000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x1000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD64u, 1u)) = '\x01';
  }
  if (cVar15 != (*(uint8 *)draft_guest_pointer(0x8007BD64u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD66u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD66u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD66u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD67u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCE1u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCE0u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCE0u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x4000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x4000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCE0u, 1u)) = '\x01';
  }
  if (cVar2 != (*(uint8 *)draft_guest_pointer(0x8007BCE0u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCE2u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCE2u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCE2u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCE3u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD69u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD68u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD68u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x4000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x4000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD68u, 1u)) = '\x01';
  }
  if (cVar16 != (*(uint8 *)draft_guest_pointer(0x8007BD68u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD6Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD6Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD6Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD6Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCE5u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCE4u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCE4u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x8000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x8000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCE4u, 1u)) = '\x01';
  }
  if (cVar3 != (*(uint8 *)draft_guest_pointer(0x8007BCE4u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCE6u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCE6u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCE6u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCE7u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD6Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD6Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD6Cu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x8000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x8000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD6Cu, 1u)) = '\x01';
  }
  if (cVar17 != (*(uint8 *)draft_guest_pointer(0x8007BD6Cu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD6Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD6Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD6Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD6Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCE9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCE8u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCE8u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x2000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x2000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCE8u, 1u)) = '\x01';
  }
  if (cVar4 != (*(uint8 *)draft_guest_pointer(0x8007BCE8u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCEAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCEAu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCEAu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCEBu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD71u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD70u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD70u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x2000) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x2000) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD70u, 1u)) = '\x01';
  }
  if (cVar18 != (*(uint8 *)draft_guest_pointer(0x8007BD70u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD72u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD72u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD72u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD73u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCEDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCECu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCECu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 4) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 4) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCECu, 1u)) = '\x01';
  }
  if (cVar5 != (*(uint8 *)draft_guest_pointer(0x8007BCECu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCEEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCEEu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCEEu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCEFu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD75u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD74u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD74u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 4) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 4) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD74u, 1u)) = '\x01';
  }
  if (cVar19 != (*(uint8 *)draft_guest_pointer(0x8007BD74u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD76u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD76u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD76u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD77u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCF1u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCF0u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCF0u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 1) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 1) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCF0u, 1u)) = '\x01';
  }
  if (cVar6 != (*(uint8 *)draft_guest_pointer(0x8007BCF0u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCF2u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCF2u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCF2u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCF3u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD79u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD78u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD78u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 1) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 1) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD78u, 1u)) = '\x01';
  }
  if (cVar20 != (*(uint8 *)draft_guest_pointer(0x8007BD78u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD7Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD7Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD7Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD7Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCF5u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCF4u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCF4u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x10) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x10) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCF4u, 1u)) = '\x01';
  }
  if (cVar7 != (*(uint8 *)draft_guest_pointer(0x8007BCF4u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCF6u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCF6u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCF6u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCF7u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD7Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD7Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD7Cu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x10) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x10) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD7Cu, 1u)) = '\x01';
  }
  if (cVar21 != (*(uint8 *)draft_guest_pointer(0x8007BD7Cu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD7Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD7Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD7Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD7Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCF9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCF8u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCF8u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x40) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x40) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCF8u, 1u)) = '\x01';
  }
  if (cVar8 != (*(uint8 *)draft_guest_pointer(0x8007BCF8u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCFAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCFAu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCFAu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCFBu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD81u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD80u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD80u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x40) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x40) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD80u, 1u)) = '\x01';
  }
  if (cVar22 != (*(uint8 *)draft_guest_pointer(0x8007BD80u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD82u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD82u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD82u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD83u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BCFDu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCFCu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BCFCu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x80) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x80) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BCFCu, 1u)) = '\x01';
  }
  if (cVar9 != (*(uint8 *)draft_guest_pointer(0x8007BCFCu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BCFEu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BCFEu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BCFEu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BCFFu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD85u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD84u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD84u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x80) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x80) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD84u, 1u)) = '\x01';
  }
  if (cVar23 != (*(uint8 *)draft_guest_pointer(0x8007BD84u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD86u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD86u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD86u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD87u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD01u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD00u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD00u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x20) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x20) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD00u, 1u)) = '\x01';
  }
  if (cVar10 != (*(uint8 *)draft_guest_pointer(0x8007BD00u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD02u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD02u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD02u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD03u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD89u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD88u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD88u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x20) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x20) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD88u, 1u)) = '\x01';
  }
  if (cVar24 != (*(uint8 *)draft_guest_pointer(0x8007BD88u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD8Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD8Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD8Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD8Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD05u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD04u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD04u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 8) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 8) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD04u, 1u)) = '\x01';
  }
  if (cVar11 != (*(uint8 *)draft_guest_pointer(0x8007BD04u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD06u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD06u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD06u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD07u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD8Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD8Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD8Cu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 8) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 8) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD8Cu, 1u)) = '\x01';
  }
  if (cVar25 != (*(uint8 *)draft_guest_pointer(0x8007BD8Cu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD8Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD8Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD8Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD8Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD09u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD08u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD08u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 2) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 2) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD08u, 1u)) = '\x01';
  }
  if (cVar12 != (*(uint8 *)draft_guest_pointer(0x8007BD08u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD0Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD0Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD0Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD0Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD91u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD90u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD90u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 2) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 2) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD90u, 1u)) = '\x01';
  }
  if (cVar26 != (*(uint8 *)draft_guest_pointer(0x8007BD90u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD92u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD92u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD92u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD93u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD0Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD0Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD0Cu, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x800) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x800) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD0Cu, 1u)) = '\x01';
  }
  if (cVar13 != (*(uint8 *)draft_guest_pointer(0x8007BD0Cu, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD0Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD0Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD0Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD0Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD95u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD94u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD94u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x800) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x800) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD94u, 1u)) = '\x01';
  }
  if (cVar27 != (*(uint8 *)draft_guest_pointer(0x8007BD94u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD96u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD96u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD96u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD97u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD11u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD10u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD10u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x100) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x100) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD10u, 1u)) = '\x01';
  }
  if (cVar14 != (*(uint8 *)draft_guest_pointer(0x8007BD10u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD12u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD12u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD12u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD13u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD99u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD98u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD98u, 1u)) = '\0';
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) & 0x100) != 0) || (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) & 0x100) != 0)) {
    (*(uint8 *)draft_guest_pointer(0x8007BD98u, 1u)) = '\x01';
  }
  if (cVar28 != (*(uint8 *)draft_guest_pointer(0x8007BD98u, 1u))) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD9Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD9Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD9Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD9Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD15u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD14u, 1u));
  if (((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)))) &&
     ((((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0 || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u)))))) {
    cVar30 = '\0';
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BD14u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD14u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD16u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD16u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD16u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD17u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD9Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD9Cu, 1u));
  if (((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)))) &&
     ((((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0 || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u)))))) {
    cVar30 = '\0';
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BD9Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD9Cu, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD9Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD9Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD9Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD9Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD19u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD18u, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)) < 0xf7)) {
    if (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) {
      cVar30 = '\0';
    }
    else {
      cVar30 = '\0';
      if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u))) {
        cVar30 = '\x01';
      }
    }
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BD18u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD18u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD1Au, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD1Au, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD1Au, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD1Bu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BDA1u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDA0u, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', (*(uint8 *)draft_guest_pointer(0x8007BCC8u, 1u)) < 0xf7)) {
    if (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) {
      cVar30 = '\0';
    }
    else {
      cVar30 = '\0';
      if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCCCu, 1u))) {
        cVar30 = '\x01';
      }
    }
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BDA0u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDA0u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDA2u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDA2u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDA2u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDA3u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD1Du, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD1Cu, 1u));
  if (((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCC9u, 1u)))) &&
     ((((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0 || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCCDu, 1u)))))) {
    cVar30 = '\0';
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BD1Cu, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD1Cu, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD1Eu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD1Eu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD1Eu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD1Fu, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BDA5u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDA4u, 1u));
  if (((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCC9u, 1u)))) &&
     ((((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0 || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) || (cVar30 = '\x01', 8 < (*(uint8 *)draft_guest_pointer(0x8007BCCDu, 1u)))))) {
    cVar30 = '\0';
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BDA4u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDA4u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDA6u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDA6u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDA6u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDA7u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BD21u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD20u, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', (*(uint8 *)draft_guest_pointer(0x8007BCC9u, 1u)) < 0xf7)) {
    if (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) {
      cVar30 = '\0';
    }
    else {
      cVar30 = '\0';
      if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCCDu, 1u))) {
        cVar30 = '\x01';
      }
    }
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BD20u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BD20u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BD22u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BD22u, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BD22u, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BD23u, 1u)) = 0;
    }
  }
  (*(uint8 *)draft_guest_pointer(0x8007BDA9u, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDA8u, 1u));
  if ((((*(uint32 *)draft_guest_pointer(0x8007BDF0u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE48u, 4u)) - 1U)) || (cVar30 = '\x01', (*(uint8 *)draft_guest_pointer(0x8007BCC9u, 1u)) < 0xf7)) {
    if (((*(uint32 *)draft_guest_pointer(0x8007BDF4u, 4u)) == 0) || (1 < (*(uint32 *)draft_guest_pointer(0x8007BE4Cu, 4u)) - 1U)) {
      cVar30 = '\0';
    }
    else {
      cVar30 = '\0';
      if (0xf6 < (*(uint8 *)draft_guest_pointer(0x8007BCCDu, 1u))) {
        cVar30 = '\x01';
      }
    }
  }
  bVar1 = cVar30 != (*(uint8 *)draft_guest_pointer(0x8007BDA8u, 1u));
  (*(uint8 *)draft_guest_pointer(0x8007BDA8u, 1u)) = cVar30;
  if (bVar1) {
    (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) = (*(uint32 *)draft_guest_pointer(0x80039C68u, 4u)) + 1;
    (*(uint8 *)draft_guest_pointer(0x8007BDAAu, 1u)) = (*(uint8 *)draft_guest_pointer(0x8007BDAAu, 1u)) == '\0';
    if (!(uint8)(*(uint8 *)draft_guest_pointer(0x8007BDAAu, 1u))) {
      (*(uint8 *)draft_guest_pointer(0x8007BDABu, 1u)) = 0;
    }
  }
  return;
}

static uint32 shell_movie_name_matches(uint32 literal, const uint8 *name)
{
    uint32 index = 0u, left, right;
    sint32 comparison = 0;
    while (r_u8(literal + index)) {
        left = draft_missing_call(0x8001E2ACu, (uint32)r_u8(literal + index)) & 255u;
        right = draft_missing_call(0x8001E2ACu, (uint32)name[index]) & 255u;
        if (right < left) { comparison = 1; break; }
        if (left < right) { comparison = -1; break; }
        ++index;
    }
    if (name[index]) comparison = -1;
    return comparison == 0;
}

static sint32 shell_string_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    if (kind != PSX_FORMAT_STRING_REFERENCE) return 0;
    argument->reference = *(const XportMemoryRef *)context;
    return 1;
}

static void shell_format_string(char *output, uint32 capacity, uint32 format, XportMemoryRef string)
{
    psx_format_arguments_bounded(xport_host_ref(output), capacity, xport_guest_ref(format),
        xport_guest_ref(0x8002E168u), shell_string_argument, &string);
}

static uint32 shell_frame_image_native(const uint8 *name, uint32 resource)
{
    uint32 entry, index, data, bytes;
    if (shell_movie_name_matches(0x8003A300u, name)) return 0u;
    if (!resource) { w_u32(0x8007BE50u, (uint32)-2); return 0u; }
    entry = r_u32(resource + 0x44u);
    for (index = 0u; (sint32)index < r_s32(resource + 0x40u); ++index, entry += 80u) {
        if (shell_movie_name_matches(entry, name)) {
            data = resource + r_u32(entry + 72u);
            bytes = r_u32(r_u32(resource + 0x44u) + index * 80u + 68u);
            return shell_sub_8003D3A0(data, bytes, 8);
        }
    }
    w_u32(0x8007BE50u, 1u);
    return 0u;
}

void shell_sub_800419E8(uint32 screen)
{
    uint32 framed, index, resource, row, axis, words[4], frame_names[64];
    uint32 texture, buffer;
    uint8 name[64], image_name[64];
    FUNCTION_MARKER(0x800419E8u, "SHELL.BIN");
    w_u8(screen + 118u, 1u); w_u8(screen + 121u, 1u); w_u8(screen + 120u, 1u);
    w_u8(screen + 116u, 0u); w_u8(screen + 117u, 0u);
    w_u8(0x8007A274u, 0u);
    memset(name, 0, sizeof(name));
    shell_format_string((char *)name, sizeof(name), 0x80039FDCu, xport_guest_ref(screen));
    framed = shell_movie_name_matches(0x80039FE8u, name) ||
        shell_movie_name_matches(0x80039FFCu, name);
    if (!framed)
    {
        name[9] = 0u;
        framed = shell_movie_name_matches(0x8003A010u, name);
    }
    if (framed)
    {
        for (row = 0u; row < 64u; row += 4u) {
            for (axis = 0u; axis < 4u; ++axis)
                words[axis] = r_u32(0x8003A01Cu + (row + axis) * 4u);
            for (axis = 0u; axis < 4u; ++axis)
                frame_names[row + axis] = words[axis];
        }
        w_u32(0x8007BB8Cu, 0x80042A88u);
        resource = shell_sub_8005F580(0x8003A11Cu, 0u, 1u);
        for (index = 0u; index < 4u; ++index)
        {
            memset(image_name, 0, sizeof(image_name));
            if (!memchr(frame_names + index * 16u, 0, 64u))
                draft_fail_fast("Unterminated movie frame name", index);
            shell_format_string((char *)image_name, sizeof(image_name), 0x80039FDCu,
                xport_host_ref(frame_names + index * 16u));
            texture = shell_frame_image_native(image_name, resource);
            shell_sub_8003D890(texture);
        }
    }
    else w_u32(0x8007BB8Cu, 0u);
    buffer = r_u32(0x8007A228u);
    shell_sub_80056CB4(buffer, buffer + 0x40000u);
}

void shell_sub_80056CB4(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x80056CB4u, "SHELL.BIN");
    w_u32(0x8007BB94u, first);
    w_u32(0x8007BB98u, second);
}

uint32 shell_sub_8004D9D8(void)
{
    static const uint32 callback_offsets[3] = {0x5C, 0x68, 0x64};
    static const uint32 flag_offsets[3] = {0x74, 0x77, 0x76};
    uint32 screen, result = 0, callback, index, buffer, packet;
    sint32 queued;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8004D9D8, "SHELL.BIN");
    screen = r_u32(0x8007BA68);
    for (index = 0; index < 3; ++index)
    {
        if (r_u8(screen + flag_offsets[index]))
        {
            callback = r_u32(screen + callback_offsets[index]);
            if (callback)
            {
                if (index == 1u) draft_indirect_call(callback, screen);
                else shell_screen_call_native(callback, screen);
            }
        }
    }
    if (r_u8(screen + 0x78))
    {
        callback = r_u32(screen + 0x6C);
        if (callback) result = shell_screen_result_native(callback, screen);
    }
    if (r_u8(screen + 0x79))
    {
        callback = r_u32(screen + 0x70);
        if (callback) shell_screen_event_native(callback, screen, result);
    }
    if (r_u8(screen + 0x75) && r_u32(screen + 0x60))
    {
        DrawSync(0);
        callback = r_u32(screen + 0x60);
        shell_screen_call_native(callback, screen);
        rectangle.x = 0;
        rectangle.y = 0;
        rectangle.w = 512;
        rectangle.h = 480;
        DrawSync(0);
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
        buffer = r_u32(0x8007BF4C);
        w_u32(0x8007BF88, DrawSync(0));
        if (r_u8(0x8007BF98))
        {
            queued = r_s32(0x8007BFA4);
            packet = r_u32(0x8007BF9C);
            index = 0;
            if (queued > 0)
            {
                do
                {
                    ++index;
                    draft_missing_call(0x8001704C, packet, r_u32(packet + 8));
                    queued = r_s32(0x8007BFA4);
                    packet += 12;
                } while ((sint32)index < queued);
            }
            w_u32(0x8007BFA4, 0);
        }
        w_u32(0x8007BF8C, draft_missing_call(0x80015DB8, (uint32)2));
        draft_missing_call(0x80017408, buffer + 0x5C);
        draft_missing_call(0x80017348, buffer);
        draft_missing_call(0x800172D8, r_u32(buffer + 0x74) + 0x17FC);
        draft_missing_call(0x8001722C, r_u32(0x8007BED0), (uint32)0x600);
        draft_missing_call(0x8001722C, r_u32(0x8007BF48), (uint32)0x600);
        if (r_u8(0x8007BF91))
        {
            draft_missing_call(0x8001722C, r_u32(0x8007BECC), (uint32)0x600);
            draft_missing_call(0x8001722C, r_u32(0x8007BF44), (uint32)0x600);
        }
    }
    return result == 1;
}

void shell_sub_8005F3A4(uint32 player)
{
    uint32 mode_address = 0x8007BE48u + player * 4u;
    uint32 reconnect, packet, type, state;
    FUNCTION_MARKER(0x8005F3A4u, "SHELL.BIN");
    reconnect = (r_u8(0x8007BCD4u + player) && r_u32(mode_address) != 3u) ||
        r_u8(0x8007BCD0u + player);
    w_u8(0x8007BCD0u + player, 0u);
    w_u8(0x8007BCD4u + player, r_u32(mode_address) == 3u);
    w_u32(mode_address, 0u);
    packet = player ? 0x8007BE20u : 0x8007BDF8u;
    type = r_u8(packet + 1u) >> 4u;
    if (reconnect || r_u8(0x8007BCD8u + player))
    {
        state = draft_missing_call(0x8001B3D8u, player);
        if (state == 2u || state == 6u)
        {
            w_u8(0x8007BCD8u + player, 0u);
            draft_missing_call(0x8001B728u, player << 4u, 1u, 0u);
        }
        else w_u8(0x8007BCD8u + player, 1u);
    }
    if (type == 7u)
    {
        state = draft_missing_call(0x8001B2D8u, player ? 16u : 0u, 2u, 0u);
        w_u32(mode_address, state ? 2u : 1u);
    }
}

void shell_sub_80060C7C(void)
{
    FUNCTION_MARKER(0x80060C7C, "SHELL.BIN");
    w_u32(0x80038674, 0);
    draft_missing_call(0x800158AC, (uint32)0x80038D90, (uint32)0, (uint32)0x60);
    w_u32(0x80038D90, 0);
    w_u32(0x80038D9C, 1);
    w_u32(0x80038DA8, 2);
    w_u32(0x80038DCC, 6);
    w_u32(0x80038DD8, 7);
    w_u32(0x80038D98, 3);
    w_u32(0x80038DA4, 4);
    w_u32(0x80038DB0, 4);
    w_u32(0x80038DB4, 3);
    w_u32(0x80038DBC, 3);
    w_u32(0x80038DC0, 4);
    w_u32(0x80038DC8, 4);
    w_u32(0x80038DD4, 3);
    w_u32(0x80038DE0, 3);
    w_u32(0x80038DE4, 8);
    w_u32(0x80038DEC, 3);
}

void shell_sub_80061F00(void)
{
    uint32 offset, row, sample, block, index;
    FUNCTION_MARKER(0x80061F00, "SHELL.BIN");
    shell_sub_80060C7C();
    draft_missing_call(0x8001BE18, (uint32)0x800385D0, (uint32)0x8003AAE4);
    draft_missing_call(0x8001BE18, (uint32)0x800385CC, (uint32)0x8003AAEC, (uint32)0x8003AAF0);
    draft_missing_call(0x8001BE18, (uint32)0x80038D48, (uint32)0x8003AAEC, (uint32)0x8003AAF0);
    w_u32(0x80038668, 5);
    w_u32(0x80039C58, 4);
    w_u32(0x80038644, 0x7F);
    w_u32(0x80038660, 0);
    w_u32(0x80038664, 0);
    for (index = 0; index < 12; ++index) w_u32(0x800385DC + index * 4, 0);
    w_u32(0x80038648, 0x1F);
    w_u32(0x8003869C, 0);
    w_u32(0x800386A0, 0);
    w_u32(0x800386A4, 0);
    for (offset = 0; offset < 0x5F0; offset += 0x98) {
        w_u32(0x800387E8 + offset, 0);
        w_u32(0x800387EC + offset, 0);
        for (row = 0; row < 4; ++row) {
            block = offset + row * 0x24;
            w_u32(0x80038778 + block, 0);
            w_u16(0x80038772 + block, 0xFFFF);
            for (sample = 0; sample < 13; ++sample)
                w_u16(0x80038758 + block + sample * 2, 0xFFFF);
            w_u32(0x80038774 + block, row == 0 ? 0x800000 : 0);
        }
    }
    w_u32(0x80038778, 1);
    for (index = 0; index < 13; ++index) w_u32(0x8003863C - index * 4, 0);
    w_u32(0x8003866C, 0);
    w_u32(0x80038670, 0);
    w_u32(0x80038678, 0);
    w_u32(0x80038640, 0);
    w_u32(0x80039C8C, 0);
    w_u32(0x80039C78, 1);
    w_u32(0x80039C7C, 0);
    w_u32(0x80039C74, 0);
    w_u32(0x80039C90, 0);
    w_u32(0x80039C88, 0);
    w_u32(0x80039C84, 0);
}

void shell_sub_80060B0C(void)
{
    FUNCTION_MARKER(0x80060B0C, "SHELL.BIN");
    draft_missing_call(0x800158AC, (uint32)0x800385CC, (uint32)0, (uint32)0x780);
    w_u32(0x80038668, 5);
    w_u32(0x8003864C, 4);
    w_u32(0x80038650, 0);
    w_u32(0x80038654, 4);
    w_u32(0x80038664, 0);
    w_u32(0x80038660, 0);
    w_u32(0x80038664, 0);
    w_u8(0x800386DF, 1);
    w_u8(0x800386F4, 1);
    w_u32(0x800386B0, 1);
    w_u32(0x800386AC, 1);
    w_u32(0x800386A8, 0);
    w_u32(0x800386B4, 0);
    w_u32(0x800386B8, 0);
    w_u32(0x800386C4, 1);
    w_u32(0x800386C0, 1);
    w_u32(0x800386BC, 0);
    w_u32(0x800386C8, 0);
    w_u32(0x800386CC, 0);
    w_u32(0x800386D4, 1);
    w_u32(0x800386D8, 1);
    w_u32(0x8007A258, 0);
    w_u32(0x8007A260, 0);
    shell_sub_80040D10();
    w_u32(0x8007A260, 1);
    shell_sub_80040D10();
    w_u32(0x8007A258, 1);
    w_u32(0x8007A260, 0);
    shell_sub_80040D10();
    w_u32(0x8007A260, 1);
    shell_sub_80040D10();
    w_u32(0x8007A258, 0);
    w_u32(0x8007A260, 0);
    draft_missing_call(0x8001BE18, (uint32)0x800385D0, (uint32)0x8003AAE4);
    draft_missing_call(0x8001BE18, (uint32)0x800385CC, (uint32)0x8003AAEC, (uint32)0x8003AAF0);
    draft_missing_call(0x8001BE18, (uint32)0x80038D48, (uint32)0x8003AAEC, (uint32)0x8003AAF0);
    w_u8(0x8007BFD1, 0);
    w_u8(0x8007BFD0, 0);
    w_u32(0x80039C58, 4);
    w_u32(0x80039D1C, 0);
    w_u8(0x8007BFD2, 0);
    w_u8(0x8007C006, 0);
    w_u8(0x8007C007, 0);
    w_u32(0x80039C90, 0);
}

void shell_sub_80063940(const void *media, const void *rectangle)
{
    uint32 media_copy[4], rectangle_copy[2];
    FUNCTION_MARKER(0x80063940, "SHELL.BIN");
    memset(media_copy, 0, sizeof(media_copy));
    memset(rectangle_copy, 0, sizeof(rectangle_copy));
    draft_missing_call(0x800158AC, (uint32)0x8007E6F0, (uint32)0, (uint32)0xA4);
    if (media) memcpy(media_copy, media, sizeof(media_copy));
    if (rectangle) memcpy(rectangle_copy, rectangle, sizeof(rectangle_copy));
    w_u32(0x8007E720, media_copy[0]);
    w_u32(0x8007E724, media_copy[1]);
    w_u32(0x8007E728, media_copy[2]);
    w_u32(0x8007E72C, media_copy[3]);
    w_u32(0x8007E730, rectangle_copy[0]);
    w_u32(0x8007E734, rectangle_copy[1]);
}

void shell_sub_800631D0(void)
{
    uint32 index, delay;
    FUNCTION_MARKER(0x800631D0, "SHELL.BIN");
    draft_missing_call(0x800158AC, (uint32)0x8007C244, (uint32)0, (uint32)0x124);
    delay = r_u32(0x80039C5C) ? 16 : 1;
    VSync(delay);
    sub_800203F8();
    draft_missing_call(0x800156DC, (uint32)0x66FFF);
    draft_missing_call(0x80020268, (uint32)0x19000);
    /* todo: reconcile the original1582C SDK initializer during final integration */
    native_sound_init();
    draft_missing_call(0x8001FDB8, (uint32)1);
    draft_missing_call(0x8001E4DC, (uint32)127, (uint32)127);
    draft_missing_call(0x80020138);
    draft_missing_call(0x800201F8);
    draft_missing_call(0x8001FC78, (uint32)0);
    draft_missing_call(0x8001F70C, (uint32)0, (uint32)0);
    draft_missing_call(0x80020968, (uint32)0, (uint32)0, (uint32)1);
    draft_missing_call(0x8001E2EC, (uint32)0, (uint32)127, (uint32)127);
    draft_missing_call(0x8001FC78, (uint32)3);
    draft_missing_call(0x8001FC58);
    draft_missing_call(0x8001F70C, (uint32)40, (uint32)40);
    shell_sub_80063834(64);
    shell_sub_800637FC();
    draft_missing_call(r_u8(0x8007C36A) ? 0x8001E4CC : 0x8001E4BC);
    for (index = 0; index < 16; ++index) w_u32(0x8007C340 - index * 4, 0);
}

static uint32 shell_find_screen(uint32 name)
{
    uint32 node = r_u32(0x8007BA6Cu);
    while (node)
    {
        uint32 offset = 0u;
        sint32 comparison = 0;
        while (r_u8(node + offset))
        {
            uint32 left = draft_missing_call(0x8001E2ACu, (uint32)r_u8(node + offset)) & 255u;
            uint32 right = draft_missing_call(0x8001E2ACu, (uint32)r_u8(name + offset)) & 255u;
            if (left != right) { comparison = left > right ? 1 : -1; break; }
            ++offset;
        }
        if (r_u8(name + offset)) comparison = -1;
        if (!comparison) return node;
        node = r_u32(node + 0x80u);
    }
    return 0u;
}

static uint32 shell_find_named_item(uint32 node, uint32 name)
{
    for (; node; node = r_u32(node + 180u))
    {
        uint32 offset = 0u;
        while (r_u8(node + offset))
        {
            uint32 left = draft_missing_call(0x8001E2ACu, (uint32)r_u8(node + offset)) & 255u;
            uint32 right = draft_missing_call(0x8001E2ACu, (uint32)r_u8(name + offset)) & 255u;
            if (left != right) break;
            ++offset;
        }
        if (!r_u8(node + offset) && !r_u8(name + offset)) return node;
    }
    return 0u;
}

static void shell_select_bound_item(uint32 owner, uint32 binding_offset, uint32 count_offset,
    uint32 head_offset, uint32 next_offset, uint32 index_offset, uint32 selected_offset)
{
    uint32 binding = r_u32(owner + binding_offset), node;
    sint32 selected, last;
    if (!binding) return;
    selected = r_s32(binding);
    if (selected < 0) selected = 0;
    last = (sint32)(r_u32(owner + count_offset) - 1u);
    if (last < selected) selected = last;
    for (node = r_u32(owner + head_offset); node; node = r_u32(node + next_offset))
        if (r_s32(node + index_offset) == selected) { w_u32(owner + selected_offset, node); break; }
}

uint32 shell_sub_8004D838(uint32 screen)
{
    uint32 binding, item;
    sint32 selected, last;
    FUNCTION_MARKER(0x8004D838, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    binding = r_u32(screen + 0x2C);
    if (binding)
    {
        selected = r_s32(binding);
        if (selected < 0) selected = 0;
        last = (sint32)(r_u32(screen + 0x28) - 1);
        if (last < selected) selected = last;
        item = r_u32(screen + 0x20);
        if (!item) return 0;
        do
        {
            if (r_s32(item + 0x38) == selected)
            {
                w_u32(screen + 0x1C, item);
                break;
            }
            item = r_u32(item + 0xB4);
        } while (item);
    }
    for (item = r_u32(screen + 0x20); item; item = r_u32(item + 0xB4))
    {
        shell_select_bound_item(item, 0x84, 0x80, 0x78, 0xD0, 0xD8, 0x74);
        shell_select_bound_item(item, 0x9C, 0x98, 0x90, 0x138, 0x130, 0x8C);
    }
    return 0;
}

static uint32 shell_control_find_named_item(uint32 node, uint32 name)
{
    while (node) {
        uint32 offset = 0, left, right;
        sint32 comparison = 0;
        while (r_u8(node + offset)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(node + offset)) & 255;
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + offset)) & 255;
            if (right < left) { comparison = 1; break; }
            if (left < right) { comparison = -1; break; }
            ++offset;
        }
        if (r_u8(name + offset))
            comparison = -1;
        if (!comparison)
            return node;
        node = r_u32(node + 0xB4);
    }
    return 0;
}

void shell_sub_80043DF0(uint32 screen)
{
    uint32 first = 0, inversion, config, vibration, player, base, item, index;
    static const uint32 offsets[4] = {0, 4, 16, 12};
    FUNCTION_MARKER(0x80043DF0, "SHELL.BIN");
    if (screen && (sint32)(r_u32(screen + 0x28) - 1) >= 0)
        for (first = r_u32(screen + 0x20); first && r_u32(first + 0x38); first = r_u32(first + 0xB4)) {}
    w_u32(first + 0x84, 0x800386D0);
    inversion = shell_control_find_named_item(r_u32(screen + 0x20), 0x8003A1FC);
    config = shell_control_find_named_item(r_u32(screen + 0x20), 0x8003A210);
    player = r_u32(r_u32(first + 0x74) + 0xD8) != 0;
    base = player ? 0x800386BC : 0x800386A8;
    item = inversion;
    for (index = 0; index < 4; ++index)
    {
        w_u32(item + 0x84, base + offsets[index]);
        if (index < 3) item = r_u32(item + 0xB4);
    }
    vibration = shell_control_find_named_item(r_u32(screen + 0x20), 0x8003A228);
    w_u32(vibration + 0x84, player ? 0x800386C4 : 0x800386B0);
    w_u32(config + 0x84, player ? 0x800386D8 : 0x800386D4);
    w_u32(0x8007A258, player);
    shell_sub_8004D838(screen);
}

static uint32 shell_names_equal(uint32 left, uint32 right)
{
    uint32 index = 0u;
    while (r_u8(left + index))
    {
        if ((uint8)draft_missing_call(0x8001E2ACu, (uint32)r_u8(left + index)) !=
            (uint8)draft_missing_call(0x8001E2ACu, (uint32)r_u8(right + index))) return 0u;
        ++index;
    }
    return r_u8(right + index) == 0u;
}

sint32 shell_sub_8003D8EC(uint32 node)
{
    uint32 owner, next, previous;
    FUNCTION_MARKER(0x8003D8EC, "SHELL.BIN");
    if (!node) return -2;
    next = r_u32(node + 0x40);
    owner = r_u32(node + 0x44);
    if (next) {
        w_u32(next + 0x3c, r_u32(node + 0x3c));
        previous = r_u32(node + 0x3c);
        if (!previous) goto update_owner;
        w_u32(previous + 0x40, r_u32(node + 0x40));
    }
    previous = r_u32(node + 0x3c);
    if (previous) {
        w_u32(previous + 0x40, r_u32(node + 0x40));
        next = r_u32(node + 0x40);
        if (next) w_u32(next + 0x3c, r_u32(node + 0x3c));
    }
update_owner:
    if (r_u32(owner + 0x0) == node)
        w_u32(owner + 0x0, r_u32(node + 0x40));
    if (r_u32(owner + 0x4) == node)
        w_u32(owner + 0x4, r_u32(node + 0x3c));
    shell_sub_80045328(node);
    w_u32(owner + 0x8, r_u32(owner + 0x8) - 1);
    return 0;
}

sint32 shell_sub_8003D890(uint32 list)
{
    uint32 node;
    FUNCTION_MARKER(0x8003D890, "SHELL.BIN");
    if (!list) return -2;
    while ((node = r_u32(list)) != 0)
        if (shell_sub_8003D8EC(node) < 0) return -7;
    shell_sub_80045328(list);
    return 0;
}

uint32 shell_sub_8003D03C(void)
{
    uint32 pointer;
    FUNCTION_MARKER(0x8003D03Cu, "SHELL.BIN");
    pointer = r_u32(0x8007A228u);
    if (pointer)
    {
        shell_sub_80045328(pointer);
        w_u32(0x8007A228u, 0u);
    }
    return 0u;
}

static uint32 shell_link_name_matches(uint32 left_name, uint32 right_name)
{
    uint32 offset = 0, left, right;
    sint32 comparison = 0;
    while (r_u8(left_name + offset)) {
        left = draft_missing_call(0x8001E2AC, (uint32)r_u8(left_name + offset)) & 255;
        right = draft_missing_call(0x8001E2AC, (uint32)r_u8(right_name + offset)) & 255;
        if (right < left) { comparison = 1; break; }
        if (left < right) { comparison = -1; break; }
        ++offset;
    }
    if (r_u8(right_name + offset))
        comparison = -1;
    return comparison == 0;
}

static uint32 shell_link_host_name_matches(const uint8 *left_name, uint32 right_name)
{
    uint32 offset = 0u, left, right;
    while (left_name[offset]) {
        left = (uint8)sub_8001E2AC(left_name[offset]);
        right = (uint8)sub_8001E2AC(r_u8(right_name + offset));
        if (right != left) return 0u;
        ++offset;
    }
    return r_u8(right_name + offset) == 0u;
}

void shell_sub_8004A8BC(void)
{
    uint8 name[32];
    uint32 screen, group, target;
    FUNCTION_MARKER(0x8004A8BC, "SHELL.BIN");
    for (screen = r_u32(0x8007BA6C); screen; screen = r_u32(screen + 0x80)) {
        for (group = r_u32(screen + 0x20); group; group = r_u32(group + 0xB4)) {
            format_guest_string_native((char *)name, sizeof(name), 0x8003A2F0u,
                0x8002E168u, group + 0x1Cu);
            if (shell_link_host_name_matches(name, 0x8003A2F4))
                continue;
            for (target = r_u32(0x8007BA6C); target; target = r_u32(target + 0x80))
                if (shell_link_host_name_matches(name, target))
                    w_u32(group + 0x3C, target);
        }
    }
}

static uint32 shell_register_screen_layout(uint32 script_name, uint32 screen_name,
    const uint32 callbacks[6], uint32 data_size, uint32 *data_out, uint32 animation_callbacks,
    uint32 bank_offset, uint32 screen_offset)
{
    uint32 index[2] = {0}, resource = r_u32(0x8007BFB8u), script, screen, item, data;
    script = shell_resource_find(resource, script_name, index);
    shell_sub_80049E90(script, r_u32(r_u32(resource + 68u) + index[0] * 80u + 68u));
    screen = shell_find_screen(screen_name);
    w_u32(screen + 88u, callbacks[0]);
    for (item = 1u; item < 6u; ++item)
        w_u32(screen + 88u + item * 4u + (item >= 4u ? 4u : 0u), callbacks[item]);
    if (animation_callbacks)
        for (item = r_u32(screen + 52u); item; item = r_u32(item + 136u))
            if (r_u32(item + 88u)) w_u32(r_u32(item + 88u) + 92u, 0x8004E290u);
    for (item = 0u; item < 6u; ++item)
        if (r_u32(screen + 92u + item * 4u)) w_u8(screen + 116u + item, 1u);
    data = shell_sub_80045260(data_size);
    if (!data) return (uint32)-1;
    w_u32(data + screen_offset, screen); w_u32(data + bank_offset, r_u32(0x8007BFB4u)); w_u32(screen + 80u, data);
    *data_out = data;
    return 0u;
}

static uint32 shell_register_screen_internal(uint32 script_name, uint32 screen_name,
    const uint32 callbacks[6], uint32 data_size, uint32 *data_out, uint32 animation_callbacks)
{
    return shell_register_screen_layout(script_name, screen_name, callbacks, data_size,
        data_out, animation_callbacks, 0u, 8u);
}

static uint32 shell_register_screen(uint32 script_name, uint32 screen_name,
    const uint32 callbacks[6], uint32 data_size, uint32 *data_out)
{
    return shell_register_screen_internal(script_name, screen_name, callbacks, data_size, data_out, 1u);
}

uint32 shell_sub_80043518(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x80043518, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A1C8, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A1E0, NULL);
    w_u32(screen + 0x5C, 0x800437A4);
    w_u32(screen + 0x60, 0x80043850);
    w_u32(screen + 0x64, 0x800448BC);
    w_u32(screen + 0x70, 0x800438A4);
    w_u32(screen + 0x6C, 0x800448E0);
    w_u32(screen + 0x58, 0x80043874);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x14);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    shell_sub_80043DF0(screen);
    return 0;
}

static uint32 shell_find_indexed_item(uint32 owner, uint32 count_offset,
    uint32 head_offset, uint32 next_offset, uint32 index_offset, uint32 index)
{
    uint32 item;
    if (!owner || (sint32)(r_u32(owner + count_offset) - 1u) < (sint32)index) return 0u;
    for (item = r_u32(owner + head_offset); item; item = r_u32(item + next_offset))
        if (r_u32(item + index_offset) == index) return item;
    return 0u;
}

uint32 shell_sub_8003D9D8(void)
{
    static const uint32 settings[4] = {0x80038654, 0x8003864C, 0x80038650, 0x80038658};
    uint32 resource, index, script, bytes, screen, child, animation, data, bank, item, group;
    FUNCTION_MARKER(0x8003D9D8, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x80039E18, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x80039E34, NULL);
    w_u32(screen + 0x5C, 0x8003DF34);
    w_u32(screen + 0x60, 0x8003DF68);
    w_u32(screen + 0x64, 0x8003E994);
    w_u32(screen + 0x70, 0x8003DFBC);
    w_u32(screen + 0x6C, 0x8003E9B8);
    w_u32(screen + 0x58, 0x8003DF8C);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x18);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    for (index = 0; index < 4; ++index)
    {
        item = shell_find_indexed_item(screen, 0x28, 0x20, 0xB4, 0x38, index);
        w_u32(item + 0x84, settings[index]);
    }
    w_u8(0x8007A244, 1);
    item = shell_find_indexed_item(screen, 0x28, 0x20, 0xB4, 0x38, 3);
    group = r_u32(screen + 0x40);
    w_u8(item + 0x51, 0);
    for (index = 3; index < 5; ++index)
    {
        item = shell_find_indexed_item(group, 0x80, 0x78, 0xD0, 0xD8, index);
        w_u8(item + 0x39, 1);
    }
    w_u32(0x8007A248, 1);
    w_u32(0x8007A24C, 1);
    return 0;
}

uint32 shell_sub_8006CDF8(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, callback;
    FUNCTION_MARKER(0x8006CDF8, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B678, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B694, NULL);
    w_u32(screen + 0x5C, 0x8006D050);
    w_u32(screen + 0x60, 0x8006D370);
    w_u32(screen + 0x64, 0x8006D5DC);
    w_u32(screen + 0x70, 0x8006D3C4);
    w_u32(screen + 0x6C, 0x8006D600);
    callback = r_u32(screen + 0x5C);
    w_u32(screen + 0x58, 0x8006D394);
    if (callback) w_u8(screen + 0x74, 1);
    for (index = 1; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(28);
    if (!data) return -1;
    w_u32(0x8007E870, 1);
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(0x8007E874, 0);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8006C600(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, callback;
    FUNCTION_MARKER(0x8006C600, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B5F0, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B60C, NULL);
    w_u32(screen + 0x5C, 0x8006C858);
    w_u32(screen + 0x60, 0x8006CA5C);
    w_u32(screen + 0x64, 0x8006CC78);
    w_u32(screen + 0x70, 0x8006CAB0);
    w_u32(screen + 0x6C, 0x8006CC9C);
    callback = r_u32(screen + 0x5C);
    w_u32(screen + 0x58, 0x8006CA80);
    if (callback) w_u8(screen + 0x74, 1);
    for (index = 1; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(28);
    if (!data) return -1;
    w_u32(0x8007E868, 1);
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(0x8007E86C, 1);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8006A888(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x8006A888, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B518, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B534, NULL);
    w_u32(screen + 0x5C, 0x8006AB0C);
    w_u32(screen + 0x60, 0x8006ABA4);
    w_u32(screen + 0x64, 0x8006C018);
    w_u32(screen + 0x70, 0x8006B664);
    w_u32(screen + 0x6C, 0x8006C03C);
    w_u32(screen + 0x58, 0x8006ABC8);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u8(0x8007E859, 0);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80072D38(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank, callback;
    FUNCTION_MARKER(0x80072D38, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003BA00, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003BA1C, NULL);
    w_u32(screen + 0x5C, 0x80072FBC);
    w_u32(screen + 0x60, 0x800730F4);
    w_u32(screen + 0x64, 0x80074A98);
    w_u32(screen + 0x70, 0x8007452C);
    w_u32(screen + 0x6C, 0x80074BD0);
    w_u32(screen + 0x58, 0x80073138);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    data = shell_sub_80045260(28);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 0x0C, screen);
    w_u32(data + 4, bank);
    callback = r_u32(screen + 0x5C);
    w_u32(screen + 0x50, data);
    if (callback) w_u8(screen + 0x74, 1);
    for (index = 1; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    return 0;
}

uint32 shell_sub_8006D760(void)
{
    FUNCTION_MARKER(0x8006D760, "SHELL.BIN");
    return progress_register_screen(1);
}

uint32 shell_sub_80072038(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank, head, next;
    FUNCTION_MARKER(0x80072038, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B990, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B9AC, NULL);
    w_u32(screen + 0x5C, 0x800722C8);
    w_u32(screen + 0x60, 0x80072310);
    w_u32(screen + 0x64, 0x80072AE4);
    w_u32(screen + 0x70, 0x80072754);
    w_u32(screen + 0x6C, 0x80072B08);
    w_u32(screen + 0x58, 0x80072334);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    head = r_u32(screen + 0x20);
    w_u32(screen + 0x50, data);
    next = r_u32(head + 0xB4);
    w_u32(screen + 0x1C, next);
    return 0;
}

uint32 shell_sub_80070960(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x80070960, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B8F0, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B908, NULL);
    w_u32(screen + 0x5C, 0x80070BDC);
    w_u32(screen + 0x60, 0x80070CBC);
    w_u32(screen + 0x64, 0x80071DB0);
    w_u32(screen + 0x70, 0x80071B00);
    w_u32(screen + 0x6C, 0x80071EE8);
    w_u32(screen + 0x58, 0x80070D00);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(28);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 0x0C, screen);
    w_u32(data + 4, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80069C68(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x80069C68, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B4B0, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B4CC, NULL);
    w_u32(screen + 0x5C, 0x80069EE4);
    w_u32(screen + 0x60, 0x8006A2D8);
    w_u32(screen + 0x64, 0x8006A5DC);
    w_u32(screen + 0x70, 0x8006A32C);
    w_u32(screen + 0x6C, 0x8006A600);
    w_u32(screen + 0x58, 0x8006A2FC);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80063E30(void)
{
    FUNCTION_MARKER(0x80063E30, "SHELL.BIN");
    return progress_register_screen(0);
}

uint32 shell_sub_80074D20(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x80074D20, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003BB78, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003BB94, NULL);
    w_u32(screen + 0x5C, 0x80074F9C);
    w_u32(screen + 0x60, 0x80074FF0);
    w_u32(screen + 0x64, 0x80076330);
    w_u32(screen + 0x70, 0x80075160);
    w_u32(screen + 0x6C, 0x80076354);
    w_u32(screen + 0x58, 0x80075130);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(20);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80067820(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x80067820, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B3E8, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B404, NULL);
    w_u32(screen + 0x5C, 0x80067A9C);
    w_u32(screen + 0x60, 0x80067AE4);
    w_u32(screen + 0x64, 0x800684C0);
    w_u32(screen + 0x70, 0x80067C74);
    w_u32(screen + 0x6C, 0x800684E4);
    w_u32(screen + 0x58, 0x80067B08);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

static uint32 video_settings_find_item(uint32 item, uint32 name);

uint32 shell_sub_800687A0(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank, head, item;
    FUNCTION_MARKER(0x800687A0, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B430, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B44C, NULL);
    w_u32(screen + 0x5C, 0x80068C9C);
    w_u32(screen + 0x60, 0x80069230);
    w_u32(screen + 0x64, 0x80069924);
    w_u32(screen + 0x70, 0x80069284);
    w_u32(screen + 0x6C, 0x80069948);
    w_u32(screen + 0x58, 0x80069254);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    head = r_u32(screen + 0x20);
    w_u32(screen + 0x50, data);
    item = video_settings_find_item(head, 0x8003B458);
    w_u32(item + 0x84, 0x80039C6C);
    head = r_u32(screen + 0x20);
    item = video_settings_find_item(head, 0x8003B46C);
    w_u32(item + 0x84, 0x80039C70);
    head = r_u32(screen + 0x20);
    item = video_settings_find_item(head, 0x8003B480);
    w_u32(item + 0x84, 0x80039C74);
    return 0;
}

static uint32 video_settings_find_item(uint32 item, uint32 name)
{
    while (item) {
        uint32 index = 0, equal = 1;
        uint8 left, right;
        while (r_u8(item + index)) {
            left = draft_missing_call(0x8001E2AC, (uint32)r_u8(item + index));
            right = draft_missing_call(0x8001E2AC, (uint32)r_u8(name + index));
            if (left != right) { equal = 0; break; }
            ++index;
        }
        right = r_u8(name + index);
        if (equal && !right) return item;
        item = r_u32(item + 0xB4);
    }
    return 0;
}

uint32 shell_sub_80066830(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    uint32 descriptor, row, image, id, sequence, head;
    FUNCTION_MARKER(0x80066830, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B370, &index);
    /* fail fast on a missing mandatory script before consuming its unwritten index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B38C, NULL);
    w_u32(screen + 0x5C, 0x80066E08);
    w_u32(screen + 0x60, 0x80066EA4);
    w_u32(screen + 0x64, 0x8006743C);
    w_u32(screen + 0x70, 0x80066EF8);
    w_u32(screen + 0x6C, 0x80067584);
    w_u32(screen + 0x58, 0x80066EC8);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(24);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    object = r_u32(screen + 0x40);
    w_u32(screen + 0x50, data);
    image = r_u32(object + 0x78);
    while (image) {
        if (r_u16(image + 0x32) < 4) w_u8(image + 0x39, 1);
        image = r_u32(image + 0xD0);
    }
    w_u32(0x8007E81C, 0x8007E7CC);
    w_u32(0x8007E820, 0x8007E7B8);
    w_u32(0x8007E828, 0x8007E7D4);
    w_u32(0x8007E82C, 0x8007E7FC);
    w_u32(0x8007E824, 0);
    w_u32(0x8007E830, 0x8007E7E0);
    descriptor = r_u32(screen + 0x1C);
    row = r_u32(descriptor + 0x38);
    if (row < 4) {
        image = r_u32(descriptor + 0x74);
        id = r_u32(image + 0xD8);
        sequence = r_u32(0x8007E81C + row * 8 + id * 4);
    } else sequence = 0;
    w_u32(0x8007E834, sequence);
    head = r_u32(screen + 0x20);
    w_u32(0x8007E838, 0);
    object = video_settings_find_item(head, 0x8003B394);
    w_u32(object + 0x84, 0x80038680);
    head = r_u32(screen + 0x20);
    object = video_settings_find_item(head, 0x8003B3A4);
    w_u32(object + 0x84, 0x80038684);
    head = r_u32(screen + 0x20);
    object = video_settings_find_item(head, 0x8003B3B4);
    w_u32(object + 0x84, 0x8003867C);
    return 0;
}

uint32 shell_sub_8004FB30(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x8004FB30, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A3E8, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A404, NULL);
    w_u32(screen + 0x5C, 0x8004FDAC);
    w_u32(screen + 0x60, 0x8004FF0C);
    w_u32(screen + 0x64, 0x80051A50);
    w_u32(screen + 0x70, 0x8004FF60);
    w_u32(screen + 0x6C, 0x80051A74);
    w_u32(screen + 0x58, 0x8004FF30);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x14);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8003FD60(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x8003FD60, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x80039F70, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x80039F8C, NULL);
    w_u32(screen + 0x5C, 0x8003FFDC);
    w_u32(screen + 0x60, 0x800400AC);
    w_u32(screen + 0x64, 0x80040FBC);
    w_u32(screen + 0x70, 0x80040100);
    w_u32(screen + 0x6C, 0x800410BC);
    w_u32(screen + 0x58, 0x800400D0);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x1C);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80042C58(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x80042C58, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A188, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A1A4, NULL);
    w_u32(screen + 0x5C, 0x80042ED4);
    w_u32(screen + 0x60, 0x80042F40);
    w_u32(screen + 0x64, 0x80043138);
    w_u32(screen + 0x70, 0x80042F94);
    w_u32(screen + 0x6C, 0x8004315C);
    w_u32(screen + 0x58, 0x80042F64);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x1C);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8003ECE0(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, callback;
    FUNCTION_MARKER(0x8003ECE0, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x80039E58, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x80039E74, NULL);
    w_u32(screen + 0x5C, 0x8003EF24);
    w_u32(screen + 0x60, 0x8003F014);
    w_u32(screen + 0x64, 0x8003FA7C);
    w_u32(screen + 0x70, 0x8003F6EC);
    w_u32(screen + 0x6C, 0x8003FAA0);
    callback = r_u32(screen + 0x5C);
    w_u32(screen + 0x58, 0x8003F038);
    if (callback) w_u8(screen + 0x74, 1);
    for (index = 1; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x1C);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80046690(void)
{
    uint32 script_index = 0xFFFFFFFFu;
    uint32 resource, script, metadata, screen, item, button, data, bank;
    FUNCTION_MARKER(0x80046690u, "SHELL.BIN");
    resource = r_u32(0x8007BFB8u);
    script = shell_resource_find(resource, 0x8003A290u, &script_index);
    if (script_index == 0xFFFFFFFFu) abort();
    resource = r_u32(0x8007BFB8u);
    metadata = r_u32(r_u32(resource + 0x44u) + script_index * 80u + 0x44u);
    shell_sub_80049E90(script, metadata);
    screen = shell_find_screen(0x8003A2ACu);
    w_u32(screen + 0x5Cu, 0x80046914u);
    w_u32(screen + 0x60u, 0x80046BECu);
    w_u32(screen + 0x64u, 0x80048A10u);
    w_u32(screen + 0x70u, 0x80046D5Cu);
    w_u32(screen + 0x6Cu, 0x80048A34u);
    w_u32(screen + 0x58u, 0x80046D2Cu);
    for (item = r_u32(screen + 0x34u); item; item = r_u32(item + 0x88u)) {
        button = r_u32(item + 0x58u);
        if (button) w_u32(button + 0x5Cu, 0x8004E290u);
    }
    for (item = 0u; item < 6u; ++item)
        if (r_u32(screen + 0x5Cu + item * 4u))
            w_u8(screen + 0x74u + item, 1u);
    data = shell_sub_80045260(20u);
    if (!data) return 0xFFFFFFFFu;
    bank = r_u32(0x8007BFB4u);
    w_u32(data + 8u, screen);
    w_u8(0x8007BA62u, 0u);
    w_u32(data, bank);
    w_u32(screen + 0x50u, data);
    return 0u;
}

uint32 shell_sub_8005A720(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x8005A720, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A808, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A820, NULL);
    w_u32(screen + 0x5C, 0x8005A99C);
    w_u32(screen + 0x60, 0x8005AD4C);
    w_u32(screen + 0x64, 0x8005BE70);
    w_u32(screen + 0x70, 0x8005ADA0);
    w_u32(screen + 0x6C, 0x8005BE94);
    w_u32(screen + 0x58, 0x8005AD70);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x14);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80056230(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x80056230, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A688, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A6A4, NULL);
    w_u32(screen + 0x5C, 0x800564AC);
    w_u32(screen + 0x60, 0x800565D8);
    w_u32(screen + 0x64, 0x80056A04);
    w_u32(screen + 0x70, 0x8005662C);
    w_u32(screen + 0x6C, 0x80056A28);
    w_u32(screen + 0x58, 0x800565FC);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x18);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8005C120(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x8005C120, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A868, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A880, NULL);
    w_u32(screen + 0x5C, 0x8005C39C);
    w_u32(screen + 0x60, 0x8005C400);
    w_u32(screen + 0x64, 0x8005CDA8);
    w_u32(screen + 0x70, 0x8005C5D0);
    w_u32(screen + 0x6C, 0x8005CDCC);
    w_u32(screen + 0x58, 0x8005C424);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x18);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_80057B50(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x80057B50, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A6F8, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A710, NULL);
    w_u32(screen + 0x5C, 0x80057DCC);
    w_u32(screen + 0x60, 0x80057F64);
    w_u32(screen + 0x64, 0x800583A8);
    w_u32(screen + 0x70, 0x80057FB8);
    w_u32(screen + 0x6C, 0x80058444);
    w_u32(screen + 0x58, 0x80057F88);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x34);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8006FA48(void)
{
    uint32 resource, index, script, bytes, screen, child, object, data, bank;
    FUNCTION_MARKER(0x8006FA48, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003B878, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003B890, NULL);
    w_u32(screen + 0x5C, 0x8006FCC4);
    w_u32(screen + 0x60, 0x8006FD3C);
    w_u32(screen + 0x64, 0x80070620);
    w_u32(screen + 0x70, 0x8006FD90);
    w_u32(screen + 0x6C, 0x80070644);
    w_u32(screen + 0x58, 0x8006FD60);
    child = r_u32(screen + 0x34);
    while (child) {
        object = r_u32(child + 0x58);
        if (object) w_u32(object + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index) {
        if (r_u32(screen + 0x5C + index * 4)) w_u8(screen + 0x74 + index, 1);
    }
    data = shell_sub_80045260(20);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    return 0;
}

uint32 shell_sub_8004E3E0(void)
{
    uint32 resource, index, script, bytes, screen, data, bank, child, animation;
    FUNCTION_MARKER(0x8004E3E0, "SHELL.BIN");
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, 0x8003A348, &index);
    /* fail fast before consuming an unwritten script index */
    if (!script) abort();
    resource = r_u32(0x8007BFB8);
    resource = r_u32(resource + 0x44);
    bytes = r_u32(resource + index * 80 + 0x44);
    shell_sub_80049E90(script, bytes);
    screen = shell_title_find_screen(0x8003A360, NULL);
    w_u32(screen + 0x5C, 0x8004E664);
    w_u32(screen + 0x60, 0x8004E980);
    w_u32(screen + 0x64, 0x8004F5A8);
    w_u32(screen + 0x70, 0x8004E9D4);
    w_u32(screen + 0x6C, 0x8004F72C);
    w_u32(screen + 0x58, 0x8004E9A4);
    child = r_u32(screen + 0x34);
    while (child)
    {
        animation = r_u32(child + 0x58);
        if (animation) w_u32(animation + 0x5C, 0x8004E290);
        child = r_u32(child + 0x88);
    }
    for (index = 0; index < 6; ++index)
        if (r_u32(screen + 0x5C + index * 4))
            w_u8(screen + 0x74 + index, 1);
    data = shell_sub_80045260(0x1C);
    if (!data) return (uint32)-1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    w_u32(screen + 0x50, data);
    w_u32(data + 0x14, (uint32)-1);
    return 0;
}

void shell_sub_80063510(uint32 bank, sint32 sample, uint32 voice, uint32 left,
    uint32 right, uint32 rate, uint32 variation)
{
    SpuVoiceAttr attr = {0};
    uint32 offset = 0, index, product, sizes;
    sint32 spread;
    uint8 setting;
    FUNCTION_MARKER(0x80063510, "SHELL.BIN");
    attr.mask = 0xFF93;
    attr.voice = 1u << (voice & 31);
    attr.volume.left = left << 7;
    setting = r_u8(0x8007C369);
    attr.volume.right = right << 7;
    if (setting == 1) {
        attr.volume.left = (sint32)(left << 23) >> 17;
        attr.volume.right = (sint32)(right << 23) >> 17;
    } else if (setting == 0) {
        attr.volume.left = 0;
        attr.volume.right = 0;
    } else if (setting == 3) {
        attr.volume.left = left << 8;
        attr.volume.right = right << 8;
    }
    if (attr.volume.left > 0x3F7F) attr.volume.left = 0x3F7F;
    if (attr.volume.right > 0x3F7F) attr.volume.right = 0x3F7F;
    product = r_s16(0x8007C390 + bank * 2 + (uint32)sample * 32) * rate;
    attr.pitch = (sint32)product >> 16;
    product = attr.pitch * variation;
    spread = (sint32)product >> 15;
    if (spread) {
        sint32 random_value = (sint32)draft_missing_call(0x8001552C);
        product = attr.pitch * variation;
        spread = (sint32)product >> 15;
        /* original BREAK7/BREAK6 remain fail-fast, without host division overflow */
        if (!spread || (spread == -1 && random_value == (-2147483647 - 1))) abort();
        attr.pitch = attr.pitch + ((sint32)product >> 16) - random_value % spread;
    }
    if (sample >= 0) {
        sizes = r_u32(0x8007C284 + bank * 4);
        index = 0;
        do {
            uint16 length = r_u16(sizes);
            ++index;
            offset += length * 8;
            sizes += 2;
        } while (sample >= (sint32)index);
    }
    attr.addr = r_u32(0x8007C244 + bank * 4) + offset;
    attr.a_mode = 5; attr.r_mode = 3; attr.s_mode = 1;
    attr.ar = 0; attr.dr = 15; attr.sr = 127; attr.rr = 0; attr.sl = 15;
    SpuSetVoiceAttr(&attr);
    SpuSetKey(1, attr.voice);
    SpuGetVoiceAttr(&attr);
    w_u8(0x8007C22C + voice, 1);
}

uint32 shell_sub_8006349C(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8006349C, "SHELL.BIN");
    SpuGetAllKeysStatus((uint8 *)psx_addr(0x8007C22C, 24));
    for (voice = 12; voice < 24; ++voice) {
        if (r_u8(0x8007C22C + voice) != 1) {
            SpuSetKey(0, 1 << voice);
            return voice;
        }
    }
    return -1;
}

uint32 shell_sub_80058928(void)
{
    uint32 script_index = 0xffffffff;
    uint32 sequence, variant, resource, script, metadata, screen, item, data, bank, group, saved, voice;
    FUNCTION_MARKER(0x80058928, "SHELL.BIN");
    sequence = r_u32(0x80039C68) + 1;
    w_u32(0x80039C68, sequence);
    w_u32(0x8007BBA8, (sequence & 1) ? 1 : 2);
    variant = r_u32(0x8007BBA8);
    if (variant != 1 && variant != 2) abort();
    resource = r_u32(0x8007BFB8);
    script = shell_resource_find(resource, variant == 1 ? 0x8003A730 : 0x8003A74C, &script_index);
    if (script_index == 0xffffffff) abort();
    resource = r_u32(0x8007BFB8);
    metadata = r_u32(r_u32(resource + 0x44) + script_index * 80 + 0x44);
    shell_sub_80049E90(script, metadata);
    screen = shell_find_screen(0x8003A768);
    w_u32(screen + 0x5c, 0x80058CC8);
    w_u32(screen + 0x60, 0x80058F8C);
    w_u32(screen + 0x64, 0x8005A1EC);
    w_u32(screen + 0x70, 0x80059030);
    w_u32(screen + 0x6c, 0x8005A430);
    w_u32(screen + 0x58, 0x80058FB0);
    for (item = r_u32(screen + 0x34); item; item = r_u32(item + 0x88)) {
        uint32 button = r_u32(item + 0x58);
        if (button) w_u32(button + 0x5c, 0x8004E290);
    }
    for (item = 0; item < 6; ++item)
        if (r_u32(screen + 0x5c + item * 4)) w_u8(screen + 0x74 + item, 1);
    data = shell_sub_80045260(0x1c);
    if (!data) return -1;
    bank = r_u32(0x8007BFB4);
    w_u32(data + 8, screen);
    w_u32(data, bank);
    group = r_u32(screen + 0x20);
    w_u32(screen + 0x50, data);
    bank = r_u32(data);
    w_u32(data + 0x14, group);
    saved = r_u32(bank + 4);
    w_u32(bank + 4, 0x8000);
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218, -2);
    } else {
        uint32 right, left, rate, variation;
        sint32 bank_id;
        voice = shell_sub_8006349C();
        metadata = r_u32(bank + 0x0c);
        w_u32(0x8007C374, voice);
        w_u32(metadata + 0x10, voice);
        right = r_u8(bank + 0x11);
        bank_id = r_s16(bank);
        left = r_u8(bank + 0x10);
        rate = r_u32(bank + 4);
        variation = r_u32(bank + 8);
        shell_sub_80063510(bank_id, 4, voice, left, right, rate, variation);
    }
    voice = r_u32(0x8007C374);
    bank = r_u32(data);
    w_u32(bank + 4, saved);
    w_u32(0x8007BBC0, voice);
    w_u8(0x8007C378 + voice, 1);
    draft_missing_call(0x8001E42C, (uint32)(sint16)voice, (uint32)0, (uint32)0);
    return 0;
}

void shell_sub_8005FE04(void)
{
    PSX_RECT rectangle;
    uint32 rectangle_words[2], media_config[4], sound_index;
    char screen_name[64];
    uint32 index, sound, name, flow, selected, mode, resource;
    uint8 setting;
    FUNCTION_MARKER(0x8005FE04u, "SHELL.BIN");
    setting = r_u8(0x80039D24);
    mode = r_u32(0x80039C5C);
    w_u8(0x8007BFD3, setting);
    w_u8(0x8007BFD4u, r_u8(0x80039D25u));
    w_u8(0x8007BFD5u, r_u8(0x80039D26u));
    if (mode)
    {
        rectangle.x = 0; rectangle.y = 0; rectangle.w = 1024; rectangle.h = 512;
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
    }
    /* todo: bind pending resource and subsystem adapters during final integration */
    draft_missing_call(0x800451F0u, 0x57800u);
    draft_missing_call(0x8003CFD8u, 0x96000u);
    draft_missing_call(0x8005F7A0u, 0u, 0u);
    draft_missing_call(0x8005F89Cu, 2u, 1u, 0u, 0u, 0u);
    if (r_u32(0x80039C5Cu))
    {
        rectangle.x = 0; rectangle.y = 0; rectangle.w = 1024; rectangle.h = 512;
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
        draft_missing_call(0x8001B228u, 0x8007BDF8u, 0x8007BE20u);
        draft_missing_call(0x8001B4A8u);
        draft_missing_call(0x800158AC, (uint32)0x8007BCDC, (uint32)0, (uint32)0x88);
        draft_missing_call(0x800158AC, (uint32)0x8007BD64, (uint32)0, (uint32)0x88);
        draft_missing_call(0x80019E20u);
        draft_missing_call(0x8006118Cu, 0u);
    }
    else
    {
        draft_missing_call(0x8001B228u, 0x8007BDF8u, 0x8007BE20u);
        draft_missing_call(0x8001B4A8u);
        draft_missing_call(0x800158AC, (uint32)0x8007BCDC, (uint32)0, (uint32)0x88);
        draft_missing_call(0x800158AC, (uint32)0x8007BD64, (uint32)0, (uint32)0x88);
        draft_missing_call(0x80019E20u);
        if (!r_u32(0x80039C5Cu))
        {
            (void)r_u32(0x8003AA18);
            rectangle_words[0] = r_u32(0x8003AA18);
            (void)r_u32(0x8003AA1C);
            rectangle_words[1] = r_u32(0x8003AA1C);
            memcpy(&rectangle, rectangle_words, sizeof(rectangle));
            MoveImage(&rectangle, 512, 0);
            MoveImage(&rectangle, 0, 240);
            DrawSync(0);
        }
    }
    w_u32(0x8007BFC0u, 0u);
    native_movie_initialize();
    w_u8(0x8007C368u, 110u); w_u8(0x8007C369u, 110u);
    w_u8(0x8007C36Au, 1u);
    w_u16(0x8007C36Cu, 32u); w_u16(0x8007C36Eu, 32u);
    w_u8(0x8007C370u, 1u); w_u8(0x8007C371u, 0u); w_u8(0x8007C372u, 110u);
    for (index = 0; index < 16; ++index) w_u8(0x8007C22B - index, 1);
    for (index = 0; index < 24; ++index) w_u8(0x8007C38F - index, 0);
    draft_missing_call(0x800631D0u);
    draft_missing_call(0x8001555Cu, r_u32(0x80039C68u));
    memset(media_config, 0, sizeof(media_config)); memset(&rectangle, 0, sizeof(rectangle));
    shell_sub_80063940(media_config, &rectangle);
    resource = draft_missing_call(0x8005F580u, 0x8003AA20u, 0u, 1u);
    mode = r_u32(0x80039C5C);
    w_u32(0x8007BFB8, resource);
    if (!mode) draft_missing_call(0x8006118Cu, 4u);
    resource = draft_missing_call(0x8005F580u, 0x8003AA30u, 0u, 0u);
    mode = r_u32(0x80039C5C);
    w_u32(0x8007BFBC, resource);
    if (mode) shell_sub_80060B0C();
    else
    {
        draft_missing_call(0x8006118Cu, 4u);
        if (r_u32(0x80039C5C)) shell_sub_80060B0C();
        else
        {
            w_u8(0x8007BFD1u, 0u); w_u8(0x8007BFD0u, 0u); w_u8(0x8007BFD2u, 0u);
            w_u8(0x8007C006u, 0u); w_u8(0x8007C007u, 0u);
        }
    }
    sound = shell_resource_find(r_u32(0x8007BFB8u), 0x8003AA44u, &sound_index);
    if (!r_u32(0x80039C5Cu)) draft_missing_call(0x8006118Cu, 4u);
    w_u32(0x8007BFB4u, draft_missing_call(0x80062F50u, sound));
    draft_missing_call(0x8004DC40u);
    if (!r_u32(0x80039C5Cu)) draft_missing_call(0x8006118Cu, 4u);
    draft_missing_call(0x8004DC40u);
    w_u8(0x8007BFCFu, 1u);
    draft_missing_call(0x80041790u); draft_missing_call(0x80058928u);
    draft_missing_call(0x8006FA48u); draft_missing_call(0x8004E3E0u);
    draft_missing_call(0x8005C120u); draft_missing_call(0x80057B50u);
    draft_missing_call(0x8005A720u); draft_missing_call(0x80056230u);
    draft_missing_call(0x8003ECE0u); draft_missing_call(0x80046690u);
    draft_missing_call(0x80043518u); draft_missing_call(0x80042C58u);
    draft_missing_call(0x8004FB30u); draft_missing_call(0x8003FD60u);
    draft_missing_call(0x8003D9D8u);
    if (!r_u32(0x80039C5Cu)) draft_missing_call(0x8006118Cu, 4u);
    draft_missing_call(0x80066830u); draft_missing_call(0x80067820u);
    draft_missing_call(0x800687A0u); draft_missing_call(0x80074D20u);
    draft_missing_call(0x80063E30u); draft_missing_call(0x80069C68u);
    draft_missing_call(0x80070960u); draft_missing_call(0x80072038u);
    draft_missing_call(0x8006D760u); draft_missing_call(0x80072D38u);
    draft_missing_call(0x8006A888u); draft_missing_call(0x8006C600u);
    draft_missing_call(0x8006CDF8u);
    mode = r_u32(0x80039C5C);
    w_u8(0x8007BFCFu, 0u);
    if (!mode) draft_missing_call(0x8006118Cu, 4u);
    draft_missing_call(0x8004A8BCu);
    mode = r_u32(0x80039C5C);
    if (!mode) {
        draft_missing_call(0x8006118C, (uint32)4);
        mode = r_u32(0x80039C5C);
    }
    if (mode) {
        name = 0x8003AA5C;
        goto find_initial_screen;
    }
    if (r_u32(0x80039D1C) == 1) {
        flow = r_u32(0x80039C58);
        if (flow == 0 || flow == 3) {
            uint32 group, stage;
            if (r_u32(0x80038D58) == 0) {
                name = 0x8003AA80;
                goto find_initial_screen;
            }
            group = r_u32(0x80039C88);
            stage = r_u32(0x80039C84);
            if ((sint32)(stage + 1) < r_s32(0x80038D98 + group * 12)) {
                if (stage != 1 || group != 7) {
                    name = 0x8003AA80;
                    goto find_initial_screen;
                }
                name = 0x8003AA74;
                selected = shell_title_find_screen(name, NULL);
            } else {
                memset(screen_name, 0, sizeof(screen_name));
                group = r_u32(0x80039C88);
                /* bounded SDK formatter adapter pending; TODO: final integration */
                format_integer_native(screen_name, sizeof(screen_name), 0x8003AA68, 0x8002E168, (sint32)(group + 1));
                selected = shell_title_find_screen(0, screen_name);
            }
            w_u32(0x8007BA68, selected);
            w_u8(0x8007BFD1, 1);
            goto initial_screen_selected;
        }
    }
    if (r_u32(0x80039D1C) == 3) {
        flow = r_u32(0x80039C58);
        if (flow == 0 || flow == 3) {
            name = 0x8003AA80;
            goto find_initial_screen;
        }
    }
    if (r_u32(0x80039D1C) == 2) {
        flow = r_u32(0x80039D20);
        w_u32(0x80039C58, flow);
        name = 0x8003AA8C;
    } else name = 0x8003AA94;
find_initial_screen:
    selected = shell_title_find_screen(name, NULL);
    w_u32(0x8007BA68, selected);
initial_screen_selected:
    w_u32(0x8007BFB8u, 0u);
    draft_missing_call(0x8003D03Cu);
    draft_missing_call(0x8003CFD8u, 0x83400u);
    if (r_u32(0x80039C5C)) {
        draft_missing_call(0x80061F00);
        if (r_u32(0x80039C5C)) goto force_initial_resources_release;
    }
    draft_missing_call(0x8006118C, (uint32)4);
    if (r_u32(0x80039C5C)) {
force_initial_resources_release:
        resource = r_u32(0x8007C018);
        w_u32(0x80039C5C, 0);
        draft_missing_call(0x8003D890, resource);
        resource = r_u32(0x8007C01C);
        draft_missing_call(0x8003D890, resource);
        w_u32(0x8007C01C, 0);
        w_u32(0x8007C018, 0);
    } else {
        if (r_u32(0x8007BFB0)) {
            resource = r_u32(0x8007C018);
            draft_missing_call(0x8003D890, resource);
            resource = r_u32(0x8007C01C);
            draft_missing_call(0x8003D890, resource);
            w_u32(0x8007C01C, 0);
            w_u32(0x8007C018, 0);
        }
        if (!r_u32(0x80039C5C)) draft_missing_call(0x8006118C, (uint32)4);
    }
    w_u8(0x8007C010u, 0u);
    draft_missing_call(0x8006118Cu, 1u);
}

uint32 shell_sub_8005FC28(void)
{
    uint32 frame, ordering_table, index, packet, count, value, stop, queued;
    FUNCTION_MARKER(0x8005FC28, "SHELL.BIN");
    if (r_u32(0x80039C5C) != 0) w_u32(0x8007BFB0, 0);
    shell_sub_8005FE04();
    w_u8(0x8007BFFA, 0);
    w_u8(0x8007BFFB, 0);
    w_u8(0x8007BFFC, 0);
    w_u8(0x8007BFFD, 0);
    w_u8(0x8007C00C, 1);
    w_u32(0x8007C008, 0);
    for (;;) {
        uint32 alternate = r_u8(0x8007BF90) == 0;
        w_u8(0x8007BF90, alternate);
        w_u32(0x8007BF4C, alternate ? 0x8007BED4 : 0x8007BE5C);
        frame = r_u32(0x8007BF4C);
        ordering_table = r_u32(frame + 0x74);
        ClearOTagR((uint32 *)psx_addr(ordering_table, 0x1800), 0x600);
        if (r_u8(0x8007BF91) != 0) {
            frame = r_u32(0x8007BF4C);
            ordering_table = r_u32(frame + 0x70);
            if (ordering_table != 0)
                ClearOTagR((uint32 *)psx_addr(ordering_table, 0x1800), 0x600);
        }
        draft_missing_call(0x8005D590);
        w_u32(0x8007BB38, 0);
        w_u32(0x8007BB3C, 0);
        value = r_u32(0x8007BFDC);
        stop = r_u8(0x8007BFFD);
        w_u32(0x8007BFDC, value + 1);
        if (stop != 0 || draft_missing_call(0x8004D9D8) == 1) break;
        frame = r_u32(0x8007BF4C);
        value = DrawSync(0);
        queued = r_u8(0x8007BF98);
        w_u32(0x8007BF88, value);
        if (queued != 0) {
            count = r_u32(0x8007BFA4);
            packet = r_u32(0x8007BF9C);
            index = 0;
            if ((sint32)count > 0) {
                do {
                    value = r_u32(packet + 8);
                    ++index;
                    /* TODO bind this SDK boundary to shared LoadImage during final integration */
                    sub_8001704C(packet, value);
                    count = r_u32(0x8007BFA4);
                    packet += 12;
                } while ((sint32)index < (sint32)count);
            }
            w_u32(0x8007BFA4, 0);
        }
        value = draft_missing_call(0x80015DB8, (uint32)2);
        w_u32(0x8007BF8C, value);
        PutDispEnv((DISPENV *)psx_addr(frame + 0x5C, sizeof(DISPENV)));
        PutDrawEnv((DRAWENV *)psx_addr(frame, sizeof(DRAWENV)));
        ordering_table = r_u32(frame + 0x74);
        DrawOTag((uint32 *)psx_addr(ordering_table + 0x17FC, sizeof(uint32)));
    }
    draft_missing_call(0x80060D1C);
    return 0;
}

void shell_sub_80058FE0(uint32 screen)
{
    uint32 mode = r_u32(0x8007BBAC);
    uint32 item = r_u32(screen + 0x20);
    uint32 table = r_u32(screen + 0x48);
    FUNCTION_MARKER(0x80058FE0, "SHELL.BIN");
    table = r_u32(table + 4);
    table += mode * 28;
    while (item != 0) {
        w_u8(item + 0x51, r_u32(table) == 0);
        item = r_u32(item + 0xB4);
        table += 4;
    }
}

static void shell_prepare_screen_resource(uint32 data, uint32 screen)
{
    uint32 resource, shared;
    resource = r_u32(data + 4);
    shared = r_u32(0x8007BFBC);
    draft_missing_call(0x8004B974, screen, resource, shared);
    resource = r_u32(data + 4);
    shared = r_u32(0x8007BFBC);
    draft_missing_call(0x8004C21C, screen, resource, shared);
    resource = r_u32(data + 4);
    shared = r_u32(0x8007BFBC);
    draft_missing_call(0x8004B2DC, screen, resource, shared);
    w_u8(screen + 0x74, 0);
    w_u8(screen + 0x75, 0);
    w_u8(screen + 0x76, 1);
    w_u8(screen + 0x79, 1);
    w_u8(screen + 0x78, 1);
    shell_sub_8004D838(screen);
    w_u32(0x8007BA8C, 6);
    draft_missing_call(0x8004DD9C);
}

void shell_sub_8004E0BC(uint32 data, uint32 name)
{
    uint32 screen;
    FUNCTION_MARKER(0x8004E0BC, "SHELL.BIN");
    screen = r_u32(data + 8);
    if (name) w_u32(data + 4, shell_sub_8005F580(name, 0, 1));
    shell_prepare_screen_resource(data, screen);
}

void shell_load_screen_resource_host(uint32 data, const char *name)
{
    uint32 screen, resource;
    screen = r_u32(data + 8);
    if (name) {
        resource = native_load_resource_host(name, 1);
        if (resource) w_u32(resource + 0x44, resource + 0x48);
        else w_u32(0x8007BE50, 0xFFFFFFFD);
        w_u32(data + 4, resource);
    }
    shell_prepare_screen_resource(data, screen);
}

void shell_sub_80058CC8(uint32 screen)
{
    uint32 data, initial_mode, selection, item, variant, voice;
    uint32 media[4], rectangle[2] = {0, 0};
    sint32 volume, random;
    FUNCTION_MARKER(0x80058CC8, "SHELL.BIN");
    w_u8(0x8007E859, 0);
    w_u32(0x8007BBD0, 0x3c0);
    w_u8(0x8007BBB1, 0);
    initial_mode = r_u32(0x80039C58);
    data = r_u32(screen + 0x50);
    selection = initial_mode == 4;
    w_u32(0x8007BBAC, selection);
    item = shell_find_indexed_item(screen, 0x28, 0x20, 0xb4, 0x38, selection);
    w_u32(screen + 0x1c, item);
    shell_sub_80058FE0(screen);
    variant = r_u32(0x8007BBA8);
    if (variant != 1 && variant != 2) abort();
    shell_sub_8004E0BC(data, variant == 1 ? 0x8003A770 : 0x8003A788);
    w_u8(0x8007BBB8, 0);
    media[0] = r_u32(0x8003A7A0);
    media[1] = r_u32(0x8003A7A4);
    media[2] = r_u32(0x8003A7A8);
    media[3] = r_u32(0x8003A7AC);
    shell_sub_80063940(media, rectangle);
    voice = r_u32(0x8007BBC0);
    w_u8(0x8007C378 + voice, 0);
    volume = (sint16)(r_u32(0x80038654) * 21);
    draft_missing_call(0x8001E42C, (uint32)(sint16)voice, (uint32)volume, (uint32)volume);
    random = draft_missing_call(0x8001552C);
    w_u16(0x8007BBBA, random % 300 + 150);
    random = draft_missing_call(0x8001552C);
    w_u16(0x8007BBBE, random % 300 + 150);
    random = draft_missing_call(0x8001552C);
    w_u8(0x8007BFD2, 0);
    w_u8(0x8007BBC4, 0);
    w_u16(0x8007BBBC, random % 300 + 150);
}

static uint32 shell_asset_name_is_none(uint32 name)
{
    return name && shell_link_name_matches(name, 0x8003A300);
}

uint32 shell_sub_8004B10C(uint32 image, uint32 primary, uint32 secondary)
{
    uint32 index, resource, data, bytes, texture;
    sint32 mode;
    FUNCTION_MARKER(0x8004B10C, "SHELL.BIN");
    if (shell_asset_name_is_none(image)) {
        w_u32(image + 0x1C, 0);
        return 0;
    }
    resource = r_u8(image + 0x38) ? secondary : primary;
    data = shell_resource_find(resource, image, &index);
    if (!data) return -7;
    if (r_u8(image + 0x8C))
        mode = (sint16)(r_u16(image + 0x8E) | 4);
    else
        mode = 8;
    bytes = r_u32(r_u32(resource + 0x44) + index * 80 + 0x44);
    texture = shell_sub_8003D3A0(data, bytes, mode);
    w_u32(image + 0x1C, texture);
    return r_u32(image + 0x1C) ? 0 : -7;
}

static uint32 shell_load_group_assets(uint32 group, uint32 primary, uint32 secondary)
{
    uint32 item, result;
    for (item = r_u32(group + 120u); item; item = r_u32(item + 208u))
    {
        result = shell_sub_8004B10C(item, primary, secondary);
        if ((sint32)result < 0) return result;
    }
    for (item = r_u32(group + 144u); item; item = r_u32(item + 312u))
    {
        result = draft_missing_call(0x8004AC98u, item, primary, secondary);
        if ((sint32)result < 0) return result;
    }
    return 0u;
}

uint32 shell_sub_8004B974(uint32 screen, uint32 primary, uint32 secondary)
{
    uint32 group, item, offset, result;
    FUNCTION_MARKER(0x8004B974u, "SHELL.BIN");
    if (!screen || (!primary && !secondary)) return (uint32)-2;
    if (!primary) primary = secondary;
    if (!secondary) secondary = primary;
    /* Preserve image lists before widget lists across both fixed groups */
    for (offset = 64u; offset <= 68u; offset += 4u)
    {
        group = r_u32(screen + offset);
        if (!group) continue;
        for (item = r_u32(group + 120u); item; item = r_u32(item + 208u))
        {
            result = shell_sub_8004B10C(item, primary, secondary);
            if ((sint32)result < 0) return result;
        }
    }
    for (offset = 64u; offset <= 68u; offset += 4u)
    {
        group = r_u32(screen + offset);
        if (!group) continue;
        for (item = r_u32(group + 144u); item; item = r_u32(item + 312u))
        {
            result = draft_missing_call(0x8004AC98u, item, primary, secondary);
            if ((sint32)result < 0) return result;
        }
    }
    return 0u;
}

uint32 shell_sub_8004C21C(uint32 screen, uint32 primary, uint32 secondary)
{
    uint32 group, item, result;
    FUNCTION_MARKER(0x8004C21Cu, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (group = r_u32(screen + 32u); group; group = r_u32(group + 180u))
    {
        item = r_u32(group + 136u);
        if (item) {
            result = draft_missing_call(0x8004AC98u, item, primary, secondary);
            if ((sint32)result < 0) return result;
        }
        item = r_u32(group + 112u);
        if (item) {
            result = shell_sub_8004B10C(item, primary, secondary);
            if ((sint32)result < 0) return result;
        }
        result = shell_load_group_assets(group, primary, secondary);
        if ((sint32)result < 0) return result;
    }
    return 0u;
}

static void shell_widget_parameters_native(uint32 widget, XportMemoryRef parameters, XportMemoryRef color)
{
    uint32 index, row, column, word, offset;
    uint16 half;
    uint8 byte;
    if ((parameters.kind != XPORT_MEMORY_REF_GUEST && parameters.kind != XPORT_MEMORY_REF_HOST) ||
        (color.kind != XPORT_MEMORY_REF_GUEST && color.kind != XPORT_MEMORY_REF_HOST)) abort();
    if (parameters.kind == XPORT_MEMORY_REF_HOST) {
        if (!parameters.host_pointer) abort();
        memset(parameters.host_pointer, 0, 160);
    } else {
        draft_missing_call(0x800158AC, parameters.guest_address, (uint32)0, (uint32)160);
    }
    if (color.kind == XPORT_MEMORY_REF_HOST && !color.host_pointer) abort();
    for (index = 0; index < 3; ++index) {
        word = r_u32(widget + 0x58 + index * 4);
        if (parameters.kind == XPORT_MEMORY_REF_GUEST)
            w_u32(parameters.guest_address + 0x30 + index * 4, word);
        else
            memcpy((uint8 *)parameters.host_pointer + 0x30 + index * 4, &word, sizeof(word));
    }
    for (index = 0; index < 3; ++index) {
        half = r_u16(widget + 0x64 + index * 4);
        if (parameters.kind == XPORT_MEMORY_REF_GUEST)
            w_u16(parameters.guest_address + 0x40 + index * 2, half);
        else
            memcpy((uint8 *)parameters.host_pointer + 0x40 + index * 2, &half, sizeof(half));
    }
    widget += r_u32(widget + 0xC8) * 44;
    for (index = 0; index < 3; ++index) {
        byte = r_u8(widget + 0x70 + index);
        if (color.kind == XPORT_MEMORY_REF_GUEST)
            w_u8(color.guest_address + index, byte);
        else
            ((uint8 *)color.host_pointer)[index] = byte;
    }
    for (index = 0; index < 9; ++index) {
        half = (uint16)(0 - (uint32)r_u16(widget + 0x74 + index * 2));
        if (parameters.kind == XPORT_MEMORY_REF_GUEST)
            w_u16(parameters.guest_address + 0x5C + index * 2, half);
        else
            memcpy((uint8 *)parameters.host_pointer + 0x5C + index * 2, &half, sizeof(half));
    }
    for (row = 0; row < 3; ++row) {
        for (column = 0; column < 3; ++column) {
            half = r_u16(widget + 0x86 + row * 6 + column * 2);
            offset = 0x7C + column * 6 + row * 2;
            if (parameters.kind == XPORT_MEMORY_REF_GUEST)
                w_u16(parameters.guest_address + offset, half);
            else
                memcpy((uint8 *)parameters.host_pointer + offset, &half, sizeof(half));
        }
    }
    for (index = 0; index < 3; ++index) {
        byte = r_u8(widget + 0x98 + index);
        if (parameters.kind == XPORT_MEMORY_REF_GUEST)
            w_u8(parameters.guest_address + 0x9C + index, byte);
        else
            ((uint8 *)parameters.host_pointer)[0x9C + index] = byte;
    }
}

void sub_8004AAA4(uint32 widget, uint32 parameters, uint32 color)
{
    FUNCTION_MARKER(0x8004AAA4, "SHELL.BIN");
    shell_widget_parameters_native(widget, xport_guest_ref(parameters), xport_guest_ref(color));
}

uint32 sub_8004AC98(uint32 widget, uint32 primary, uint32 secondary)
{
    uint32 resource, index, data, texture, model, flags, bytes, mode, depth_bias, target;
    uint32 parameters[40];
    uint8 color[4];
    FUNCTION_MARKER(0x8004AC98, "SHELL.BIN");
    if (!(widget + 0x1C) || !shell_names_equal(widget + 0x1C, 0x8003A300)) {
        resource = r_u8(widget + 0x4A) ? secondary : primary;
        data = shell_resource_find(resource, widget + 0x1C, &index);
        if (!data) return -7;
        mode = r_u8(widget + 0xD0) ? 4 : 8;
        bytes = r_u32(resource + 0x44);
        bytes = r_u32(bytes + index * 80 + 0x44);
        texture = shell_sub_8003D3A0(data, bytes, mode);
        w_u32(widget + 0x38, texture);
        if (!r_u32(widget + 0x38)) return -7;
    }
    if (!(widget + 0x110) || !shell_names_equal(widget + 0x110, 0x8003A300)) {
        resource = r_u8(widget + 0x4A) ? secondary : primary;
        data = shell_resource_find(resource, widget + 0x110, &index);
        if (!data) return -7;
        bytes = r_u32(resource + 0x44);
        bytes = r_u32(bytes + index * 80 + 0x44);
        texture = shell_sub_8003D3A0(data, bytes, 4);
        w_u32(widget + 0x3C, texture);
        if (!texture) return -7;
    }
    if (widget && shell_names_equal(widget, 0x8003A300)) return 0;
    resource = r_u8(widget + 0x49) ? secondary : primary;
    data = shell_resource_find(resource, widget, &index);
    if (!data) return -7;
    shell_widget_parameters_native(widget, xport_host_ref(parameters), xport_host_ref(color));
    /* legacy repair: the original fourth color byte has no producer */
    color[3] = 0;
    if (r_u8(widget + 0xD0)) w_u32(widget + 0x4C, r_u32(widget + 0x4C) | 64);
    flags = r_s16(widget + 0x4C);
    depth_bias = r_u32(widget + 0xD4);
    model = shell_model_create_refs_native(data, xport_host_ref(parameters), flags,
        xport_host_ref(color), depth_bias, 1);
    w_u32(widget + 0x40, model);
    if (!model) return -7;
    if ((r_u32(widget + 0x4C) & 63) == 5) w_u32(model + 0x80, r_u32(widget + 0x38));
    if ((r_u32(widget + 0x4C) & 63) == 6) {
        target = r_u32(widget + 0x40);
        texture = r_u32(widget + 0x3C);
        w_u32(target + 0x80, texture);
        target = r_u32(widget + 0x40);
        sub_80055BFC(target);
    }
    return 0;
}

uint32 shell_sub_8004B2DC(uint32 screen, uint32 primary, uint32 secondary)
{
    uint32 item, name, resource, data, index, bytes, texture, model, copy, animation;
    uint32 a, b, c, d;
    sint32 flags;
    FUNCTION_MARKER(0x8004B2DC, "SHELL.BIN");
    if (!screen || (!primary && !secondary)) return -2;
    if (!r_u32(screen + 0x34)) return 2;
    if (!primary) primary = secondary;
    else if (!secondary) secondary = primary;
    for (item = r_u32(screen + 0x34); item; item = r_u32(item + 0x88)) {
        name = item + 0x1C;
        if (!shell_asset_name_is_none(name)) {
            resource = r_u8(item + 0x6D) ? secondary : primary;
            data = shell_resource_find(resource, name, &index);
            if (!data) return -7;
            flags = (r_u32(item + 0x54) & 0x40) || r_u8(item + 0x6E) ? 4 : 8;
            bytes = r_u32(r_u32(resource + 0x44) + index * 80 + 0x44);
            texture = shell_sub_8003D3A0(data, bytes, flags);
            w_u32(item + 0x64, texture);
            if (!r_u32(item + 0x64)) return -7;
        }
        name = item + 0x38;
        if (!shell_asset_name_is_none(name)) {
            resource = r_u8(item + 0x6D) ? secondary : primary;
            data = shell_resource_find(resource, name, &index);
            if (!data) return -7;
            bytes = r_u32(r_u32(resource + 0x44) + index * 80 + 0x44);
            texture = shell_sub_8003D3A0(data, bytes, 4);
            w_u32(item + 0x68, texture);
            if (!texture) return -7;
        }
        if (!shell_asset_name_is_none(item)) {
            resource = r_u8(item + 0x6D) ? secondary : primary;
            data = shell_resource_find(resource, item, &index);
            if (!data) return -7;
            flags = r_s16(item + 0x54);
            model = draft_missing_call(0x80051EC0, data, (uint32)0, (uint32)flags, (uint32)0, (uint32)0);
            w_u32(item + 0x5C, model);
            if (!model) return -7;
            if ((r_u32(item + 0x54) & 0x3F) == 5)
                w_u32(model + 0x80, r_u32(item + 0x64));
            if ((r_u32(item + 0x54) & 0x3F) == 6) {
                model = r_u32(item + 0x5C);
                texture = r_u32(item + 0x68);
                w_u32(model + 0x80, texture);
                model = r_u32(item + 0x5C);
                draft_missing_call(0x80055BFC, model);
            }
            model = r_u32(item + 0x5C);
            w_u32(model + 0x4D4, r_u32(item + 0x80));
            if (r_u8(item + 0x6E)) {
                flags = (sint16)(r_u16(item + 0x54) | 0x40);
                copy = draft_missing_call(0x80051EC0, data, (uint32)0, (uint32)flags, (uint32)0, (uint32)0);
                w_u32(item + 0x60, copy);
                if (!copy) return -7;
                a = r_u32(item + 0x70); b = r_u32(item + 0x74);
                c = r_u32(item + 0x78); d = r_u32(item + 0x7C);
                w_u32(copy + 0x294, a); w_u32(copy + 0x298, b);
                w_u32(copy + 0x29C, c); w_u32(copy + 0x2A0, d);
                copy = r_u32(item + 0x60);
                w_u8(copy + 0x290, 1);
                copy = r_u32(item + 0x60);
                w_u32(copy + 0x4D4, r_u32(item + 0x80));
                if ((r_u32(item + 0x54) & 0x3F) == 5) {
                    copy = r_u32(item + 0x60);
                    texture = r_u32(item + 0x64);
                    w_u32(copy + 0x80, texture);
                }
                if ((r_u32(item + 0x54) & 0x3F) == 6) {
                    copy = r_u32(item + 0x60);
                    texture = r_u32(item + 0x68);
                    w_u32(copy + 0x80, texture);
                    copy = r_u32(item + 0x60);
                    draft_missing_call(0x80055BFC, copy);
                }
            }
        }
        animation = r_u32(item + 0x58);
        model = r_u32(item + 0x5C);
        w_u32(animation + 0x54, model);
        animation = r_u32(item + 0x58);
        draft_missing_call(0x8003C110, animation);
    }
    return 0;
}
