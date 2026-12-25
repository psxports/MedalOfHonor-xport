#include "psx_gpu.h"
#include "game_shell_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

extern uint32 xport_bios_init_card(uint32 mode);
extern uint32 xport_bios_start_card(void);

SHELL_RESOURCES shell_resources;

uint32 shell_stat_float_bits(uint32 value)
{
    if ((sint32)value >= 0) return psx_float_bits(__floatsisf((sint32)value));
    uint32 half = (value >> 1) | (value & 1);
    uint32 bits = psx_float_bits(__floatsisf((sint32)half));
    return psx_float_bits(psx_float_value(bits) + psx_float_value(bits));
}

void shell_write_stat(SHELL_STATISTICS *stats, uint32 row, uint32 value)
{
    if (row >= stats->rows) abort();
    /* both screens have six glyphs and no minus sign */
    if (value > 999999) value = 999999;
    int length = snprintf(stats->text[row], sizeof(stats->text[row]), "%u", (unsigned)value);
    if (length < 1 || length > 6) abort();
}

void shell_init_stat_grid(SHELL_STATISTICS *stats)
{
    for (uint32 frame = 0; frame < 2; ++frame) {
        for (uint32 row = 0; row < stats->rows; ++row) {
            for (uint32 column = 0; column < 6; ++column) {
                POLY_FT4 *poly = &stats->digits[row][frame][column];
                setPolyFT4(poly);
                setSemiTrans(poly, 0);
            }
        }
    }
}

void shell_layout_stat_row(SCREEN_STATE *screen, const char *group, uint32 row, uint32 frame, uint32 x, uint32 y)
{
    SHELL_STATISTICS *stats = screen->statistics;
    if (row >= stats->rows || frame >= 2) abort();
    SHELL_GROUP *digits = shell_find_group(screen, group);
    for (uint32 column = 0; column < 6 && stats->text[row][column]; ++column) {
        uint32 glyph = (uint32)(stats->text[row][column] - '0');
        if (glyph >= 10) abort();
        SHELL_IMAGE *image = shell_find_image(digits, glyph);
        if (!image || !image->texture || !image->texture->first) abort();
        const SHELL_TEXTURE *texture = image->texture->first;
        POLY_FT4 *poly = &stats->digits[row][frame][column];
        for (uint32 vertex = 0; vertex < 4; ++vertex) {
            poly->p[vertex].uv.u = texture->uv[vertex * 2];
            poly->p[vertex].uv.v = texture->uv[vertex * 2 + 1];
        }
        poly->p[1].attr = (uint16)texture->page;
        poly->p[0].attr = (uint16)texture->clut;
        uint32 right = x + (uint16)texture->width - 1;
        uint32 bottom = y + (uint16)texture->height - 1;
        setXY4(poly, x, y, right, y, x, bottom, right, bottom);
        uint32 color = image->color.start;
        setRGB0(poly, (uint8)color, (uint8)(color >> 8), (uint8)(color >> 16));
        x += texture->width;
    }
}

void shell_submit_stat_grid(SHELL_STATISTICS *stats)
{
    uint32 frame = shell_display.page;
    if (frame >= 2) abort();
    uint32 *entry = &shell_display.current->primary_ot[1020];
    for (uint32 row = 0; row < stats->rows; ++row) {
        for (uint32 column = 0; column < 6 && stats->text[row][column]; ++column) {
            AddPrim(entry, &stats->digits[row][frame][column]);
        }
    }
}

SHELL_STATISTICS *shell_allocate_statistics(uint32 rows)
{
    FUNCTION_MARKER(0x80045260u, "SHELL.BIN");
    if (rows != 13 && rows != 15) abort();
    SHELL_STATISTICS *stats = calloc(1, sizeof(*stats));
    if (!stats) return NULL;
    stats->rows = rows;
    uint32 bytes = rows * sizeof(*stats->digits);
    stats->digits = gpu_packet_alloc(bytes);
    if (!stats->digits) {
        free(stats);
        return NULL;
    }
    memset(stats->digits, 0, bytes);
    return stats;
}

uint32 shell_allocate_arena(uint32 bytes)
{
    FUNCTION_MARKER(0x800451F0u, "SHELL.BIN");
    shell_resources.arena_used = 0;
    shell_resources.arena_capacity = bytes;
    shell_resources.image_count = 0;
    uint32 size = (bytes / 220) * sizeof(*shell_resources.image_packets);
    shell_resources.image_packets = gpu_packet_alloc(size);
    if (!shell_resources.image_packets) return ~0u;
    memset(shell_resources.image_packets, 0, size);
    return 0;
}

sint32 shell_allocate_work_buffer(uint32 bytes)
{
    FUNCTION_MARKER(0x8003CFD8u, "SHELL.BIN");
    SHELL_DIRECTORY *work = &shell_resources.work;
    if (work->file) return -8;
    work->file = calloc(bytes, 1);
    if (!work->file) return -7;
    work->capacity = bytes;
    return 0;
}

SHELL_DISPLAY shell_display;

uint32 shell_init_display(uint32 packet_count, uint32 secondary)
{
    FUNCTION_MARKER(0x8005F7A0, "SHELL.BIN");
    ResetGraph(3);
    SetGraphDebug(0);
    memset(&shell_display, 0, sizeof(shell_display));
    SHELL_SCREEN_PACKETS *packets = &shell_display.packets;
    if (!gpu_register_packet_range(packets, sizeof(*packets)) ||
        !gpu_register_packet_range((void *)gpu_dma_nop_terminator, sizeof(gpu_dma_nop_terminator))) abort();
    /* screen exit chains a four-word VRAM copy before the NOP terminator */
    packets->copy[0] = 0x04000000u | gpu_packet_link((uintptr)gpu_dma_nop_terminator);
    packets->copy[1] = 0x80000000u;
    packets->copy[4] = 0x00010002u;
    for (uint32 i = 0; i < 2; ++i) {
        shell_display.frames[i].primary_ot = gpu_packet_alloc(1536 * sizeof(uint32));
        if (!shell_display.frames[i].primary_ot) return 0xFFFFFFFB;
    }
    if ((uint8)secondary) {
        for (uint32 i = 0; i < 2; ++i) {
            shell_display.frames[i].secondary_ot = gpu_packet_alloc(1536 * sizeof(uint32));
            if (!shell_display.frames[i].secondary_ot) return 0xFFFFFFFB;
        }
    }
    if ((sint32)packet_count > 0) {
        shell_display.queue = calloc(packet_count, sizeof(*shell_display.queue));
        if (!shell_display.queue) return 0xFFFFFFFC;
        shell_display.capacity = packet_count;
        shell_display.queued = 0;
        shell_display.queue_enabled = 1;
    }
    SetDispMask(1);
    return 0;
}

uint32 shell_set_display_mode(uint32 mode, uint32 background, uint32 red, uint32 green, uint32 blue)
{
    uint32 width = 512, height = 240, value, *pointer;
    FUNCTION_MARKER(0x8005F89C, "SHELL.BIN");
    if (mode >= 4) return 0xFFFFFFFE;
    if (mode == 0) width = 256;
    else if (mode == 1) width = 320;
    else if (mode == 2) {
        shell_display.widescreen = 1;
        shell_display.multiplier = 5;
        shell_display.divisor = 8;
    } else {
        height = 256;
        shell_display.widescreen = 1;
        shell_display.multiplier = 2;
        shell_display.divisor = 3;
    }
    shell_display.mode = mode;
    SetDefDrawEnv(&shell_display.frames[0].draw, 0, 0, width, height);
    SetDefDrawEnv(&shell_display.frames[1].draw, 0, height, width, height);
    SetDefDispEnv(&shell_display.frames[0].display, 0, height, width, height);
    SetDefDispEnv(&shell_display.frames[1].display, 0, 0, width, height);
    shell_display.right = width - 1;
    shell_display.bottom = height - 1;
    shell_display.width = width;
    shell_display.height = height;
    shell_display.left = 0;
    shell_display.top = 0;
    shell_display.center_x = (width - 1) >> 1;
    shell_display.center_y = (height - 1) >> 1;
    if ((uint8)background != 0) {
        shell_display.frames[0].draw.isbg = 1;
        shell_display.frames[1].draw.isbg = 1;
        shell_display.frames[1].draw.r0 = red;
        shell_display.frames[1].draw.g0 = green;
        shell_display.frames[1].draw.b0 = blue;
        shell_display.frames[0].draw.r0 = red;
        shell_display.frames[0].draw.g0 = green;
        shell_display.frames[0].draw.b0 = blue;
    } else {
        shell_display.frames[0].draw.isbg = 0;
        shell_display.frames[1].draw.isbg = 0;
        shell_display.color[0] = 0xFF;
        shell_display.color[1] = 0xFF;
        shell_display.color[2] = 0xFF;
    }
    shell_display.background = background;
    shell_display.current = &shell_display.frames[0];
    shell_display.page = 1;
    value = psx_float_bits(__floatsisf((sint32)width));
    value = __mulsf3PSX(value, 0x3FDDB3D7);
    value = __mulsf3PSX(value, 0x3F000000);
    value = (uint32)__fixsfsi(psx_float_value(value));
    shell_display.projection = value;
    InitGeom();
    SetGeomOffset(width >> 1, height >> 1);
    SetGeomScreen((sint32)value);
    pointer = shell_display.frames[0].primary_ot;
    ClearOTagR(pointer, 0x600);
    pointer = shell_display.frames[0].secondary_ot;
    if (pointer != 0) ClearOTagR(pointer, 0x600);
    return 0;
}

static void shell_loading_link_texture(POLY_FT4 *packets)
{
    AddPrim(&shell_display.current->primary_ot[3], &packets[shell_display.page]);
}

static void shell_flush_uploads(void)
{
    if (!shell_display.queue_enabled) return;
    for (uint32 i = 0; (sint32)i < (sint32)shell_display.queued; ++i) {
        if (i >= shell_display.capacity) abort();
        const SHELL_UPLOAD *upload = &shell_display.queue[i];
        if (gpu_load_image_span(&upload->area, upload->pixels, upload->bytes) < 0) abort();
    }
    shell_display.queued = 0;
}

void shell_draw_loading(void)
{
    SHELL_FRAME *frame;
    uint32 *head;
    uint8 alternate;
    FUNCTION_MARKER(0x800619C0, "SHELL.BIN");
    alternate = !shell_display.page;
    shell_display.page = alternate;
    shell_display.current = &shell_display.frames[alternate];
    frame = shell_display.current;
    head = frame->primary_ot;
    ClearOTagR(head, 0x600);
    if (shell_display.secondary_enabled) {
        frame = shell_display.current;
        head = frame->secondary_ot;
        if (head) ClearOTagR(head, 0x600);
    }
    if (shell_session.first_entry || !shell_resources.loading.initial || shell_resources.loading.use_mgs) {
        shell_loading_link_texture(shell_display.packets.images[0]);
        shell_loading_link_texture(shell_display.packets.images[1]);
    }
    SHELL_FADE_PACKETS *packets = &shell_display.packets.loading[shell_display.page];
    setDrawMode1(&packets->mode, frame->draw.dfe, frame->draw.dtd, shell_resources.loading.page);
    AddPrim(&frame->primary_ot[1], &packets->mode);
    POLY_F4 *poly = &packets->shade;
    uint8 brightness = shell_resources.loading.brightness;
    setPolyF4(poly);
    setSemiTrans(poly, 1);
    setRGB0(poly, brightness, brightness, brightness);
    setXY4(poly, 0, 0, 512, 0, 0, 240, 512, 240);
    AddPrim(frame->primary_ot, poly);
    shell_display.draw_sync = DrawSync(0);
    shell_flush_uploads();
    shell_display.vertical_sync = VSync(2);
    PutDispEnv(&frame->display);
    PutDrawEnv(&frame->draw);
    head = frame->primary_ot;
    DrawOTag(&head[1535]);
}

const SHELL_DIRECTORY *shell_open_archive(const char *filename, uint8 work_buffer)
{
    const SHELL_DIRECTORY *resource;
    FUNCTION_MARKER(0x8005F580, "SHELL.BIN");
    resource = shell_load_archive_file(filename, work_buffer);
    if (!resource) shell_resources.archive_error = -3;
    return resource;
}

static const SHELL_ARCHIVE_ENTRY *shell_resource_find(const SHELL_DIRECTORY *directory, const char *name)
{
    FUNCTION_MARKER(0x8005F614u, "SHELL.BIN");
    if (!directory || !name) {
        shell_resources.archive_error = -2;
        return NULL;
    }
    for (uint32 i = 0; i < directory->count; ++i) {
        const SHELL_ARCHIVE_ENTRY *entry = &directory->entries[i];
        uint32 j = 0;
        while (entry->name[j] && sub_8001E2AC((uint8)entry->name[j]) == sub_8001E2AC((uint8)name[j])) {
            ++j;
        }
        if (!entry->name[j] && !name[j]) return entry;
    }
    shell_resources.archive_error = 1;
    return NULL;
}

static void shell_loading_images(const char *resource_name, const char *left_name, const char *right_name)
{
    const SHELL_DIRECTORY *directory = shell_open_archive(resource_name, 1);
    const SHELL_ARCHIVE_ENTRY *left = shell_resource_find(directory, left_name);
    uint32 bytes = left ? left->size : 0;
    shell_resources.loading.images[0] = shell_load_textures(left ? left->data : NULL, bytes, 8);
    const SHELL_ARCHIVE_ENTRY *right = shell_resource_find(directory, right_name);
    bytes = right ? right->size : 0;
    shell_resources.loading.images[1] = shell_load_textures(right ? right->data : NULL, bytes, 8);
}

void shell_update_loading(uint32 mode)
{
    SHELL_FRAME *frame;
    uint32 index, *pointer, page, flag;
    const uint8 *color;
    sint32 brightness;
    uint8 red, green, blue, alternate;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8006118C, "SHELL.BIN");
    if (!shell_resources.loading.initialized) {
        flag = shell_session.first_entry;
        shell_resources.loading.initial = 1;
        if (!flag) shell_resources.loading.progress = 30;
        memset(shell_display.packets.images, 0, sizeof(shell_display.packets.images));
        memset(shell_display.packets.loading, 0, sizeof(shell_display.packets.loading));
        for (index = 0; index < 2; ++index) {
            uint16 left = index ? 256 : 0, right = index ? 511 : 256;
            for (uint32 buffer = 0; buffer < 2; ++buffer) {
                POLY_FT4 *poly = &shell_display.packets.images[index][buffer];
                setPolyFT4(poly);
                setUV4(poly, 0, 0, 255, 0, 0, 239, 255, 239);
                setRGB0(poly, 128, 128, 128);
                setXY4(poly, left, 0, right, 0, left, 239, right, 239);
            }
        }
        shell_resources.loading.initialized = 1;
    }
    shell_resources.loading.mode = mode;
    switch (mode) {
    case 0:
        alternate = !shell_display.page;
        shell_display.page = alternate;
        shell_display.current = &shell_display.frames[alternate];
        frame = shell_display.current;
        pointer = frame->primary_ot;
        ClearOTagR(pointer, 0x600);
        if (shell_display.secondary_enabled) {
            frame = shell_display.current;
            pointer = frame->secondary_ot;
            if (pointer) ClearOTagR(pointer, 0x600);
        }
        if (shell_session.first_entry) shell_loading_images("data\\scr1\\mstill\\mlegal.rsc", "mstill\\mlegal\\legal_l.tim", "mstill\\mlegal\\legal_r.tim");
        else if (!shell_resources.loading.initial) {
            if (!level_selection.level || level_selection.mission == 11)
                shell_loading_images("data\\scr1\\mstill\\msg.rsc", "mstill\\msg\\newml.tim", "mstill\\msg\\newmr.tim");
            else shell_loading_images("data\\scr1\\mstill\\msg2.rsc", "mstill\\msg2\\nextml.tim", "mstill\\msg2\\nextmr.tim");
        } else if (shell_resources.loading.use_mgs) shell_loading_images("data\\scr1\\mstill\\mgs.rsc", "mstill\\mgs\\bloadl.tim", "mstill\\mgs\\bloadr.tim");
        for (index = 0; index < 2; ++index) {
            const SHELL_TEXTURE_LIST *list = shell_resources.loading.images[index];
            if (!list) continue;
            const SHELL_TEXTURE *texture = list->first;
            for (uint32 buffer = 0; buffer < 2; ++buffer) {
                POLY_FT4 *poly = &shell_display.packets.images[index][buffer];
                poly->p[1].attr = texture->page;
                poly->p[0].attr = texture->clut;
            }
        }
        shell_resources.loading.page = GetTPage(0, 2, 0, 0);
        for (brightness = 128; brightness >= -16; brightness -= 21) {
            shell_resources.loading.brightness = (uint8)brightness;
            if (brightness <= 0) {
                shell_resources.loading.brightness = (uint8)0;
            }
            shell_draw_loading();
        }
        shell_draw_loading();
        shell_resources.loading.mode = 1;
        break;
    case 1:
        page = GetTPage(0, 2, 0, 0);
        flag = shell_session.first_entry;
        shell_resources.loading.page = page;
        if (!flag) {
            rectangle.x = 654; rectangle.y = 207;
            if ((sint32)shell_resources.loading.progress >= 242) shell_resources.loading.progress = 241;
            rectangle.h = 6;
            red = shell_resources.loading.entry_color[0]; green = shell_resources.loading.entry_color[1]; blue = shell_resources.loading.entry_color[2];
            rectangle.w = (uint16)shell_resources.loading.progress;
            ClearImage(&rectangle, red, green, blue);
            DrawSync(0);
        }
        for (brightness = 0; brightness < 129; brightness += 21) {
            shell_resources.loading.brightness = (uint8)brightness;
            if (brightness >= 128) {
                shell_resources.loading.brightness = (uint8)128;
            }
            shell_draw_loading();
        }
        shell_resources.loading.mode = 2;
        shell_release_textures(shell_resources.loading.images[0]);
        shell_release_textures(shell_resources.loading.images[1]);
        shell_resources.loading.images[1] = 0; shell_resources.loading.images[0] = 0;
        rectangle.w = 512; rectangle.h = 512; rectangle.x = 0; rectangle.y = 0;
        ClearImage(&rectangle, 0, 0, 0); DrawSync(0);
        shell_resources.loading.mode = 2; shell_display.frames[0].draw.isbg = 1; shell_display.frames[1].draw.isbg = 1;
        break;
    case 3:
    case 4:
        if (shell_session.first_entry) break;
        rectangle.x = 142; rectangle.y = 207;
        if ((sint32)shell_resources.loading.progress >= 242) shell_resources.loading.progress = 241;
        rectangle.h = 6;
        color = mode == 3 ? shell_resources.loading.exit_color : shell_resources.loading.entry_color;
        red = color[0]; green = color[1]; blue = color[2];
        rectangle.w = (uint16)shell_resources.loading.progress;
        ClearImage(&rectangle, red, green, blue);
        red = color[0]; green = color[1]; blue = color[2];
        rectangle.y = 447;
        ClearImage(&rectangle, red, green, blue);
        shell_resources.loading.progress = shell_resources.loading.progress + (mode == 3 ? 24 : 30);
        DrawSync(0);
        break;
    }
    DrawSync(0);
}

struct SHELL_TIM
{
    PSX_RECT palette, image;
    uint8 *colors, *pixels;
    uint32 mode, palette_bytes, pixel_bytes;
};

_Static_assert(sizeof(PSX_RECT) == 8, "TIM rectangle");

uint32 shell_decode_tim(uint8 *data, uint32 bytes, SHELL_TIM *tim)
{
    GpuTimImage decoded;
    FUNCTION_MARKER(0x800767E0u, "SHELL.BIN");
    if (bytes < 20 || !gpu_read_tim_body(data + 4, bytes - 4, &decoded)) abort();
    uint32 offset = (uint32)(decoded.pixel_data - data);
    tim->mode = decoded.mode;
    if (decoded.mode & 8u) {
        if (offset < 32) abort();
        tim->palette = decoded.clut;
        tim->colors = data + (decoded.clut_data - data);
        tim->palette_bytes = offset - 32;
    }
    tim->image = decoded.pixels;
    uint32 words = (uint32)(uint16)tim->image.w * (uint16)tim->image.h;
    if (words > (bytes - offset) / 2) abort();
    tim->pixels = data + offset;
    tim->pixel_bytes = words * 2;
    return offset + tim->pixel_bytes;
}

SHELL_TEXTURE *shell_append_texture(SHELL_TEXTURE_LIST *list)
{
    FUNCTION_MARKER(0x8003D500u, "SHELL.BIN");
    if (!list) {
        shell_resources.texture_error = -2;
        return NULL;
    }
    SHELL_TEXTURE *texture = calloc(1, sizeof(*texture));
    if (!texture) {
        shell_resources.texture_error = -4;
        return NULL;
    }
    texture->previous = list->last;
    if (list->last) list->last->next = texture;
    else list->first = texture;
    list->last = texture;
    ++list->count;
    texture->owner = list;
    return texture;
}

sint32 shell_upload_texture(SHELL_TEXTURE *texture, uint32 flags, uint8 *data, uint32 bytes, uint32 *consumed)
{
    SHELL_TIM tim = {0};
    FUNCTION_MARKER(0x8003D594u, "SHELL.BIN");
    *consumed = shell_decode_tim(data, bytes, &tim);
    texture->mode = tim.mode;
    uint32 depth = tim.mode & 7u;
    uint32 blend = flags & 4u ? flags & 3u : 0u;
    texture->depth = depth;
    texture->blend = flags & 4u ? blend : 8u;
    if (depth >= 5u) return -5;
    uint32 scale = depth == 0 ? 4 : depth == 1 ? 2 : 1;
    uint32 count = depth == 0 ? 16 : depth == 1 ? 256 : tim.pixel_bytes / 2;
    if (depth < 2 && tim.palette_bytes < count * 2) abort();
    if (flags & 4u) {
        uint8 *colors = depth < 2 ? tim.colors : tim.pixels;
        for (uint32 i = 0; i < count; ++i) {
            uint16 color;
            memcpy(&color, colors + i * 2, 2);
            if (color) color |= 0x8000u;
            memcpy(colors + i * 2, &color, 2);
        }
    }
    if (depth < 2) {
        texture->clut = depth == 1 ?
            upload_palette_256(tim.colors, tim.palette.x, tim.palette.y) :
            upload_palette_16(tim.colors, tim.palette.x, tim.palette.y);
    }
    texture->width = (uint16)tim.image.w * scale;
    if (gpu_load_image_span(&tim.image, tim.pixels, tim.pixel_bytes) < 0) abort();
    DrawSync(0);
    sint32 x = tim.image.x, y = tim.image.y;
    texture->x = tim.image.x;
    texture->y = tim.image.y;
    texture->page = GetTPage(depth, blend, x, y);
    texture->height = (uint16)tim.image.h;
    sint32 v = y - (y / 256) * 256;
    sint32 bottom = (v & 255) + (sint32)texture->height - 1;
    if (bottom > 255) bottom = 255;
    sint32 u = (sint32)scale * (sint16)(x - (x / 64) * 64);
    sint32 right = (sint32)(((uint32)u & 255u) + texture->width - 1u);
    if (right > 255) right = 255;
    texture->uv[0] = texture->uv[4] = (uint8)u;
    texture->uv[1] = texture->uv[3] = (uint8)v;
    texture->uv[2] = texture->uv[6] = (uint8)right;
    texture->uv[5] = texture->uv[7] = (uint8)bottom;
    return 0;
}

SHELL_TEXTURE_LIST *shell_load_texture_list(uint8 *data, uint32 flags, uint32 bytes)
{
    FUNCTION_MARKER(0x8003D3E8u, "SHELL.BIN");
    SHELL_TEXTURE_LIST *list = calloc(1, sizeof(*list));
    if (!list) {
        shell_resources.texture_error = -4;
        return NULL;
    }
    for (;;) {
        uint32 consumed;
        SHELL_TEXTURE *texture = shell_append_texture(list);
        if (!texture) break;
        sint32 error = shell_upload_texture(texture, (uint32)(sint32)(sint16)flags, data, bytes, &consumed);
        if (error < 0) {
            shell_resources.texture_error = error;
            break;
        }
        if ((sint32)consumed >= (sint32)bytes) return list;
        bytes -= consumed;
        data += consumed;
    }
    shell_release_textures(list);
    return NULL;
}

SHELL_TEXTURE_LIST *shell_load_textures(uint8 *data, uint32 bytes, uint32 flags)
{
    FUNCTION_MARKER(0x8003D3A0u, "SHELL.BIN");
    if (!data) {
        shell_resources.texture_error = -2;
        return NULL;
    }
    return shell_load_texture_list(data, (uint32)(sint32)(sint16)flags, bytes);
}

void shell_release_statistics(SHELL_STATISTICS *stats)
{
    FUNCTION_MARKER(0x80045328, "SHELL.BIN");
    if (!stats) {
        shell_resources.allocation_error = -2;
        return;
    }
    stats->next_release = shell_display.retired_stats;
    shell_display.retired_stats = stats;
}

SCREEN_STATE *shell_create_screen(const char *name)
{
    FUNCTION_MARKER(0x80048E98u, "SHELL.BIN");
    shell_resources.arena_used += 132;
    if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity) {
        shell_resources.element_error = -3;
        return NULL;
    }
    SCREEN_STATE *screen = shell_screen_slot(name);
    if (!screen) {
        shell_resources.element_error = -3;
        return NULL;
    }
    screen->previous = shell_screens.last;
    if (screen->previous) screen->previous->next = screen;
    else shell_screens.first = screen;
    shell_screens.last = screen;
    ++shell_screens.count;
    return screen;
}

static SHELL_GROUP *shell_allocate_group(SCREEN_STATE *screen)
{
    if (!screen) {
        shell_resources.element_error = -2;
        return NULL;
    }
    shell_resources.arena_used += 188;
    SHELL_GROUP *group = NULL;
    if ((sint32)shell_resources.arena_used < (sint32)shell_resources.arena_capacity)
        group = calloc(1, sizeof(*group));
    if (!group) {
        shell_resources.element_error = -3;
        return NULL;
    }
    group->owner = screen;
    return group;
}

SHELL_GROUP *shell_append_group(SCREEN_STATE *screen)
{
    FUNCTION_MARKER(0x80048F14, "SHELL.BIN");
    SHELL_GROUP *group = shell_allocate_group(screen);
    if (!group) return NULL;
    SCREEN_STATE *state = group->owner;
    group->previous = state->last_group;
    if (group->previous) {
        group->previous->next = group;
    } else {
        state->selected = group;
        state->first_group = group;
    }
    state->last_group = group;
    group->index = state->group_count++;
    return group;
}

static SHELL_GROUP_ITEM *shell_allocate_group_item(void)
{
    shell_resources.arena_used += 140;
    if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity)
        return NULL;
    return calloc(1, sizeof(SHELL_GROUP_ITEM));
}

SHELL_GROUP_ITEM *shell_append_group_item(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x8004904C, "SHELL.BIN");
    if (!owner) {
        shell_resources.element_error = -2;
        return NULL;
    }
    SHELL_GROUP_ITEM *item = shell_allocate_group_item();
    if (!item) {
        shell_resources.element_error = -3;
        return NULL;
    }
    item->previous = owner->last_item;
    if (item->previous) {
        item->previous->next = item;
    } else {
        owner->item = item;
        owner->first_item = item;
    }
    owner->last_item = item;
    item->index = owner->item_count++;
    return item;
}

static SHELL_IMAGE *shell_allocate_image(void)
{
    SHELL_IMAGE *image = calloc(1, sizeof(*image));
    if (!image) return NULL;
    /* retain the script budget independently of the two GPU packets */
    shell_resources.arena_used += 220;
    if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity ||
        !shell_resources.image_packets || shell_resources.image_count >= shell_resources.arena_capacity / 220) {
        free(image);
        return NULL;
    }
    image->packets = shell_resources.image_packets[shell_resources.image_count++];
    return image;
}

SHELL_IMAGE *shell_append_image(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x800490F0, "SHELL.BIN");
    if (!owner) {
        shell_resources.element_error = -2;
        return NULL;
    }
    SHELL_IMAGE *image = shell_allocate_image();
    if (!image) {
        shell_resources.element_error = -3;
        return NULL;
    }
    image->previous = owner->last_image;
    if (owner->last_image) {
        owner->last_image->next = image;
    } else {
        owner->image = image;
        owner->first_image = image;
    }
    owner->last_image = image;
    image->index = owner->image_count++;
    return image;
}

static SHELL_WIDGET *shell_allocate_widget(void)
{
    shell_resources.arena_used += 320;
    if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity)
        return NULL;
    return calloc(1, sizeof(SHELL_WIDGET));
}

SHELL_WIDGET *shell_append_widget(SHELL_GROUP *owner)
{
    FUNCTION_MARKER(0x80049190, "SHELL.BIN");
    if (!owner) {
        shell_resources.element_error = -2;
        return NULL;
    }
    SHELL_WIDGET *widget = shell_allocate_widget();
    if (!widget) {
        shell_resources.element_error = -3;
        return NULL;
    }
    widget->previous = owner->last_widget;
    if (widget->previous) {
        widget->previous->next = widget;
    } else {
        owner->widget = widget;
        owner->first_widget = widget;
    }
    owner->last_widget = widget;
    widget->index = owner->widget_count++;
    return widget;
}

SHELL_MOVIE *shell_create_movie(SCREEN_STATE *screen)
{
    SCREEN_STATE *state;
    FUNCTION_MARKER(0x80049230, "SHELL.BIN");
    state = screen;
    if (!state || state->movie.present) {
        shell_resources.element_error = -2;
        return NULL;
    }
    /* retain the script allocation budget without storing a second movie */
    if (shell_resources.building_screens) {
        shell_resources.arena_used += 0x60;
        if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity) {
            shell_resources.element_error = -3;
            return NULL;
        }
    }
    state->movie = (SHELL_MOVIE){.present = 1};
    return &state->movie;
}

typedef struct
{
    uint32 kind;
    char name[28];
    uint8 single, reserved[3];
    uint32 values[4], parameters[3];
    uint8 flags[2], padding[2];
    uint32 order_value, repeated_value;
} SST_GROUP_ITEM;

typedef struct
{
    uint32 kind;
    char model[28], texture[28], second_texture[28];
    uint32 flags;
    uint8 shared, draw_copy, reserved[2];
    uint32 copy_transform[4], depth_bias;
} SST_ANIMATION;

typedef struct
{
    uint32 kind;
    uint8 single, shared_model, shared_texture;
    char model[28], texture[28];
    uint8 reserved;
    uint32 flags, screen_x, screen_y, position[3], rotation[3];
    uint32 lighting[2][11];
    uint32 lighting_index, options;
    uint8 texture_mode, padding[3];
    uint32 depth_bias, model_options[3], transform_words[3];
    uint16 transform_halves[3], alignment;
    uint32 transform_mode, scale[3];
    char second_texture[28];
} SST_WIDGET;

_Static_assert(sizeof(WIDGET_LIGHTING) == 44, "widget lighting");
_Static_assert(offsetof(WIDGET_LIGHTING, matrix) == 22, "widget matrix");
_Static_assert(offsetof(WIDGET_LIGHTING, ambient) == 40, "widget ambient");

_Static_assert(sizeof(SST_GROUP_ITEM) == 76, "SST group item");
_Static_assert(sizeof(SST_ANIMATION) == 116, "SST animation");
_Static_assert(sizeof(SST_WIDGET) == 280, "SST widget");
_Static_assert(offsetof(SST_WIDGET, flags) == 0x40, "SST widget flags");
_Static_assert(offsetof(SST_WIDGET, lighting) == 0x64, "SST widget lighting");
_Static_assert(offsetof(SST_WIDGET, second_texture) == 0xFC, "SST widget texture");
_Static_assert(offsetof(SST_ANIMATION, copy_transform) == 0x60, "SST animation transform");

_Static_assert(sizeof(CALIBRATION_BOUNDS) == 16, "SST calibration bounds");

typedef struct
{
    uint32 kind;
    char name[28];
    uint8 single, reserved[3];
    uint32 bounds[4];
} SST_IMAGE_HEADER;

typedef struct
{
    uint8 rotated, use_size, shared, reserved;
    uint32 depth, start_color, end_color, duration;
} SST_IMAGE_COLOR;

typedef struct
{
    uint32 bounds[4];
    uint8 use_size, shared, reserved[2];
    uint32 depth, color;
} SST_IMAGE_REGION;

typedef struct
{
    uint32 kind;
    char path[28];
    uint32 last_frame;
    uint8 flag, reserved[3];
} SST_MOVIE;

typedef struct
{
    uint32 kind, duration, sequence;
    sint32 mode;
    uint32 parameters[67];
    sint32 event;
    uint32 argument;
} SST_FRAME;

_Static_assert(sizeof(SST_GROUP_ITEM) == 76, "SST group item");
_Static_assert(sizeof(SST_IMAGE_HEADER) == 52, "SST image header");
_Static_assert(sizeof(SST_IMAGE_COLOR) == 20, "SST image colors");
_Static_assert(sizeof(SST_IMAGE_REGION) == 28, "SST image region");
_Static_assert(sizeof(SST_MOVIE) == 40, "SST movie");
_Static_assert(sizeof(SST_FRAME) == 292, "SST animation frame");

static uint32 shell_parse_script(const char *name)
{
    static const uint16 record_size[] = {0, 32, 64, 72, 76, 4, 80, 40, 280, 12, 116, 292, 4};
    SHELL_GROUP *group = 0;
    SCREEN_STATE *screen = 0;
    SHELL_ANIM_ITEM *animated = NULL;
    uint32 type, index;
    sint32 priority;
    FUNCTION_MARKER(0x80049E90, "SHELL.BIN");
    const SHELL_DIRECTORY *resource = shell_resources.work.size ? &shell_resources.work : NULL;
    const SHELL_ARCHIVE_ENTRY *entry = shell_resource_find(resource, name);
    if (!entry) abort();
    const uint8 *script = entry->data;
    uint32 offset = 0;
    uint32 end = entry->size;
    do {
        if (end - offset < 4) return -6;
        const uint8 *record = script + offset;
        memcpy(&type, record, sizeof(type));
        if (!type || type >= sizeof(record_size) / sizeof(record_size[0]) || record_size[type] > end - offset)
            return -6;
        switch (type) {
        case 1:
            if (!memchr(record + 4, 0, 28)) return -6;
            screen = shell_create_screen((const char *)(record + 4));
            if (!screen) return -3;
            offset += 32;
            group = 0;
            break;
        case 2:
            group = shell_append_group(screen);
            if (!group) return -3;
            if (!memchr(record + 4, 0, sizeof(group->name)) ||
                !memchr(record + 32, 0, sizeof(group->destination))) return -6;
            memcpy(group->name, record + 4, sizeof(group->name));
            memcpy(group->destination, record + 32, sizeof(group->destination));
            memcpy(&priority, record + 0x3C, sizeof(priority));
            group->draw_mode = priority;
            if (priority < 0) group->draw_mode = 0;
            if ((sint32)group->draw_mode >= 16) group->draw_mode = 15;
            offset += 64;
            break;
        case 10: {
            SST_ANIMATION animation;
            memcpy(&animation, record, sizeof(animation));
            animated = shell_append_animation_item(screen);
            if (!animated) return -3;
            if (!memchr(animation.model, 0, sizeof(animation.model)) ||
                !memchr(animation.texture, 0, sizeof(animation.texture)) ||
                !memchr(animation.second_texture, 0, sizeof(animation.second_texture))) return -6;
            memcpy(animated->model_name, animation.model, sizeof(animation.model));
            memcpy(animated->texture_name, animation.texture, sizeof(animation.texture));
            memcpy(animated->second_texture_name, animation.second_texture, sizeof(animation.second_texture));
            animated->flags = animation.flags;
            animated->shared = animation.shared;
            animated->draw_copy = animation.draw_copy;
            memcpy(animated->copy_transform, animation.copy_transform, sizeof(animation.copy_transform));
            animated->depth_bias = animation.depth_bias;
            animated->animation = shell_create_animation(animated);
            if (!animated->animation) return -3;
            offset += (uint32)sizeof(animation);
            break;
        }
        case 11: {
            SST_FRAME frame;
            memcpy(&frame, record, sizeof(frame));
            if (!animated) return -6;
            SHELL_KEYFRAME *key = shell_append_animation_frame(animated->animation, frame.mode);
            if (!key) return -3;
            memcpy(&key->initial, frame.parameters, sizeof(key->initial));
            key->current = key->initial;
            key->duration = frame.duration;
            key->sequence = frame.sequence;
            key->event = frame.event;
            key->argument = frame.argument;
            offset += (uint32)sizeof(frame);
            break;
        }
        case 5:
        case 12:
            group = shell_allocate_group(screen);
            if (!group) return -3;
            screen->layers[type == 5 ? 0 : 1] = group;
            offset += 4;
            break;
        case 3:
        case 6: {
            SST_IMAGE_HEADER image;
            SHELL_IMAGE *node;
            memcpy(&image, record, sizeof(image));
            if (image.single) {
                if (group->single_image) return -8;
                node = shell_allocate_image();
                if (!node) return -3;
                group->single_image = node;
            } else {
                node = shell_append_image(group);
                if (!node) return -3;
            }
            memcpy(node->name, image.name, sizeof(node->name));
            node->x = (uint16)image.bounds[0];
            node->y = (uint16)image.bounds[1];
            node->width = (uint16)image.bounds[2];
            node->height = (uint16)image.bounds[3];
            if (type == 3) {
                SST_IMAGE_COLOR color;
                memcpy(&color, record + sizeof(image), sizeof(color));
                node->rotated = color.rotated;
                node->use_size = color.use_size;
                node->region[2] = node->region[3] = 0xFFFF;
                node->shared = color.shared;
                node->depth = color.depth;
                node->color.start = color.start_color;
                node->color.end = color.end_color;
                node->color.current = color.start_color;
                node->color.duration = color.duration;
                offset += 72;
            } else {
                SST_IMAGE_REGION region;
                memcpy(&region, record + sizeof(image), sizeof(region));
                node->use_size = region.use_size;
                for (index = 0; index < 4; ++index) {
                    node->region[index] = (uint16)region.bounds[index];
                }
                node->has_region = 1;
                node->shared = region.shared;
                node->depth = region.depth;
                node->color.start = node->color.end = node->color.current = region.color;
                node->color.duration = 0xFFFFFFFF;
                offset += 80;
            }
            break;
        }
        case 4: {
            SST_GROUP_ITEM item;
            SHELL_GROUP_ITEM *node;
            memcpy(&item, record, sizeof(item));
            if (item.single) {
                if (group->single_item) return -8;
                node = shell_allocate_group_item();
                group->single_item = node;
            } else {
                node = shell_append_group_item(group);
            }
            if (!node) return -3;
            memcpy(node->name, item.name, sizeof(node->name));
            memcpy(node->values, item.values, sizeof(node->values));
            memcpy(node->parameters, item.parameters, sizeof(node->parameters));
            memcpy(node->flags, item.flags, sizeof(node->flags));
            node->order_value = item.order_value;
            node->color.start = node->color.end = node->color.current = item.repeated_value;
            node->color.duration = 0xFFFFFFFF;
            offset += (uint32)sizeof(item);
            break;
        }
        case 8: {
            SST_WIDGET data;
            memcpy(&data, record, sizeof(data));
            SHELL_WIDGET *widget;
            if (data.single) {
                if (group->single_widget) return -8;
                widget = shell_allocate_widget();
                group->single_widget = widget;
            } else {
                widget = shell_append_widget(group);
            }
            if (!widget) return -3;
            if (!memchr(data.model, 0, sizeof(data.model)) ||
                !memchr(data.texture, 0, sizeof(data.texture)) ||
                !memchr(data.second_texture, 0, sizeof(data.second_texture)) ||
                data.lighting_index >= 2) return -6;
            memcpy(widget->model_name, data.model, sizeof(data.model));
            memcpy(widget->texture_name, data.texture, sizeof(data.texture));
            memcpy(widget->second_texture_name, data.second_texture, sizeof(data.second_texture));
            widget->single = data.single;
            widget->shared_model = data.shared_model;
            widget->shared_texture = data.shared_texture;
            widget->flags = data.flags;
            widget->screen_x = data.screen_x;
            widget->screen_y = data.screen_y;
            memcpy(widget->position, data.position, sizeof(data.position));
            memcpy(widget->rotation, data.rotation, sizeof(data.rotation));
            memcpy(widget->lighting, data.lighting, sizeof(data.lighting));
            widget->lighting_index = data.lighting_index;
            widget->options = data.options;
            widget->texture_mode = data.texture_mode;
            widget->depth_bias = data.depth_bias;
            memcpy(widget->model_options, data.model_options, sizeof(data.model_options));
            memcpy(widget->transform_words, data.transform_words, sizeof(data.transform_words));
            memcpy(widget->transform_halves, data.transform_halves, sizeof(data.transform_halves));
            widget->transform_mode = data.transform_mode;
            memcpy(widget->scale, data.scale, sizeof(data.scale));
            offset += (uint32)sizeof(data);
            break;
        }
        case 7: {
            if (!group || group != screen->layers[0]) return -6;
            SHELL_MOVIE *movie = shell_create_movie(screen);
            if (!movie) return -3;
            SST_MOVIE clip;
            memcpy(&clip, record, sizeof(clip));
            if (!memchr(clip.path, 0, sizeof(clip.path))) return -6;
            memcpy(movie->path, clip.path, sizeof(clip.path));
            movie->last_frame = clip.last_frame;
            movie->script_flag = clip.flag;
            offset += (uint32)sizeof(clip);
            break;
        }
        case 9: {
            uint32 count;
            memcpy(&count, record + 4, sizeof(count));
            SCREEN_STATE *state = screen;
            if (!state || state->has_layout || count > (end - offset - 12) / 4) return -6;
            if (shell_resources.building_screens) {
                shell_resources.arena_used += count * 4 + 8;
                if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity) return -3;
            }
            offset += 12;
            const uint8 *values = script + offset;
            if (count == 14 && shell_name_equal("m_title", screen->name)) {
                memcpy(state->layout.title_enabled, values, sizeof(state->layout.title_enabled));
            } else if (count == 4 && shell_name_equal("m_calib", screen->name)) {
                memcpy(&state->layout.stick, values, sizeof(state->layout.stick));
            } else if (count == 30 && (shell_name_equal("m_save", screen->name) ||
                                      shell_name_equal("m_load", screen->name))) {
                memcpy(state->layout.slot_positions, values, sizeof(state->layout.slot_positions));
            } else {
                return -6;
            }
            state->has_layout = 1;
            offset += count * 4;
            break;
        }
        default:
            return -6;
        }
    } while (offset < end);
    return 0;
}

uint32 movie_screens_create(void)
{
    FUNCTION_MARKER(0x80041790, "SHELL.BIN");
    shell_parse_script("global\\script\\mcinema.sst");
    for (SCREEN_STATE *screen = shell_screens.first; screen; screen = screen->next) {
        char prefix[8];
        memcpy(prefix, screen->name, 7);
        prefix[7] = 0;
        if (!shell_name_equal(prefix, "m_movie")) continue;
        shell_bind_screen(screen, NULL);
        if (!shell_enable_screen(screen, 4)) return (uint32)-1;
    }
    return 0;
}

void calibration_reset_stick(void)
{
    static const STICK_CALIBRATION defaults = {
        {
            {128, 128},
            {0, 0},
            {255, 0},
            {255, 255},
            {0, 255},
        },
    };
    FUNCTION_MARKER(0x80040D10u, "SHELL.BIN");
    shell_calibration.active = &pad_calibration[shell_calibration.player].sticks[shell_calibration.stick];
    *shell_calibration.active = defaults;
}

static SHELL_TEXTURE_LIST *shell_frame_image_native(const char *name, const SHELL_DIRECTORY *resource)
{
    const SHELL_ARCHIVE_ENTRY *entry = shell_resource_find(resource, name);
    if (!entry) return 0;
    return shell_load_textures(entry->data, entry->size, 8);
}

void movie_screen_enter(SCREEN_STATE *screen)
{
    static const char *const frame_names[] = {
        "mframe\\l.tim", "mframe\\r.tim", "mframe\\t.tim", "mframe\\b.tim"
    };
    uint32 index;
    const SHELL_DIRECTORY *resource;
    FUNCTION_MARKER(0x800419E8u, "SHELL.BIN");
    SCREEN_STATE *phases = screen;
    phases->draw = 1;
    phases->event = 1;
    phases->input = 1;
    phases->enter = 0;
    phases->leave = 0;
    movie_route.skip_intro = 0;
    phases->movie.framed = shell_name_equal("m_movie_moh_medal", screen->name) ||
        shell_name_equal("m_movie_mov_medal", screen->name) || movie_is_briefing(screen);
    if (phases->movie.framed) {
        resource = shell_open_archive("data\\scr3\\mframe.rsc", 1);
        for (index = 0; index < 4; ++index) {
            SHELL_TEXTURE_LIST *texture = shell_frame_image_native(frame_names[index], resource);
            shell_release_textures(texture);
        }
    }
    SHELL_DIRECTORY *work = &shell_resources.work;
    shell_set_movie_buffers(work->file, work->capacity >= 0x40000u ? work->file + 0x40000u : NULL);
}

void shell_set_movie_buffers(uint8 *first, uint8 *second)
{
    FUNCTION_MARKER(0x80056CB4u, "SHELL.BIN");
    shell_resources.movie_buffers[0] = first;
    shell_resources.movie_buffers[1] = second;
}

uint32 shell_run_screen(void)
{
    SCREEN_STATE *screen;
    SHELL_FRAME *buffer;
    uint32 result;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8004D9D8, "SHELL.BIN");
    screen = shell_screens.active;
    if (!screen || !screen->callbacks)
        return 0;
    result = shell_run_callbacks(screen);
    if (screen->leave && screen->callbacks->leave)
    {
        DrawSync(0);
        screen->callbacks->leave(screen);
        rectangle.x = 0;
        rectangle.y = 0;
        rectangle.w = 512;
        rectangle.h = 480;
        DrawSync(0);
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
        buffer = shell_display.current;
        shell_display.draw_sync = DrawSync(0);
        shell_flush_uploads();
        shell_display.vertical_sync = VSync(2);
        PutDispEnv(&buffer->display);
        PutDrawEnv(&buffer->draw);
        DrawOTag(&buffer->primary_ot[1535]);
        shell_free_retired_packets();
        uint32 terminal = gpu_packet_link((uintptr)shell_display.packets.copy);
        for (uint32 i = 0; i < 2; ++i) {
            uint32 *ordering = shell_display.frames[i].primary_ot;
            ClearOTagR(ordering, 1536);
            ordering[0] = terminal;
        }
        if (shell_display.secondary_enabled) {
            for (uint32 i = 0; i < 2; ++i) {
                uint32 *ordering = shell_display.frames[i].secondary_ot;
                ClearOTagR(ordering, 1536);
                ordering[0] = terminal;
            }
        }
    }
    return result == 1;
}

void progress_new_campaign(void)
{
    FUNCTION_MARKER(0x80061F00, "SHELL.BIN");
    missions_reset();
    progress_default_name();
    level_selection.lives = 5;
    shell_session.flow = 4;
    player_progress.characters = 0x7F;
    level_selection.mission = 0;
    level_selection.level = 0;
    player_progress.shots = 0;
    player_progress.hits = 0;
    for (uint32 i = 0; i < 10; ++i)
    {
        player_progress.evaluation_totals[i] = 0;
    }
    player_progress.maps = 0x1F;
    player_progress.awards = 0;
    player_progress.unlocked_cheats = 0;
    player_progress.active_cheats = 0;
    progress_clear_records();
    for (uint32 i = 0; i < 10; ++i)
    {
        for (uint32 j = 0; j < 4; ++j)
        {
            STAGE_PROGRESS *stage = &campaign[i].stages[j];
            stage->score = -1;
            for (uint32 k = 0; k < 13; ++k)
            {
                stage->ammo[k] = 0xFFFF;
            }
            stage->health = j == 0 ? 0x800000 : 0;
        }
    }
    campaign[0].stages[0].available = 1;
    for (uint32 i = 0; i < 13; ++i)
    {
        player_progress.weapon_totals[12 - i] = 0;
    }
    player_progress.refresh_evaluation = 0;
    player_progress.evaluation_image = 0;
    player_progress.stage = 0;
    player_progress.captain_dye = 0;
    shell_session.unsaved = 0;
    shell_session.uniform[0] = 1;
    shell_session.uniform[1] = 0;
    multiplayer_settings.map = 0;
    shell_session.has_profile = 0;
    shell_session.mission = 0;
    shell_session.stage = 0;
}

void shell_reset_defaults(void)
{
    FUNCTION_MARKER(0x80060B0C, "SHELL.BIN");
    game_settings = (GAME_SETTINGS){0};
    player_progress = (PLAYER_PROGRESS){0};
    level_selection = (LEVEL_SELECTION){0};
    progress_clear_metadata();
    progress_clear_records();
    level_selection.lives = 5;
    game_settings.music_volume = 4;
    game_settings.sound_mode = 0;
    game_settings.effects_volume = 4;
    level_selection.level = 0;
    level_selection.mission = 0;
    level_selection.level = 0;
    pad_calibration[0].enabled = 1;
    pad_calibration[1].enabled = 1;
    game_settings.controls[0].vibration = 1;
    game_settings.controls[0].auto_aim = 1;
    game_settings.controls[0].invert_y = 0;
    game_settings.controls[0].auto_center = 0;
    game_settings.controls[0].zoom = 0;
    game_settings.controls[1].vibration = 1;
    game_settings.controls[1].auto_aim = 1;
    game_settings.controls[1].invert_y = 0;
    game_settings.controls[1].auto_center = 0;
    game_settings.controls[1].zoom = 0;
    game_settings.controls[0].layout = 1;
    game_settings.controls[1].layout = 1;
    shell_calibration.player = 0;
    shell_calibration.stick = 0;
    calibration_reset_stick();
    shell_calibration.stick = 1;
    calibration_reset_stick();
    shell_calibration.player = 1;
    shell_calibration.stick = 0;
    calibration_reset_stick();
    shell_calibration.stick = 1;
    calibration_reset_stick();
    shell_calibration.player = 0;
    shell_calibration.stick = 0;
    progress_default_name();
    movie_route.return_to_evaluation = 0;
    movie_route.return_to_title = 0;
    shell_session.flow = 4;
    shell_session.mode = 0;
    movie_route.from_gallery = 0;
    movie_route.medals = 0;
    shell_session.has_profile = 0;
}

SHELL_RENDERER shell_renderer;

void shell_set_camera(const VECTOR *position, const SVECTOR *rotation)
{
    FUNCTION_MARKER(0x80063940, "SHELL.BIN");
    SHELL_CAMERA *camera = &shell_renderer.camera;
    *camera = (SHELL_CAMERA){0};
    if (position) camera->position = *position;
    if (rotation) camera->rotation = *rotation;
}

uint32 shell_name_equal(const char *left, const char *right)
{
    while (*left) {
        if (sub_8001E2AC((uint8)*left) != sub_8001E2AC((uint8)*right)) return 0;
        ++left;
        ++right;
    }
    return !*right;
}

SHELL_GROUP *shell_find_group(SCREEN_STATE *screen, const char *name)
{
    SHELL_GROUP *group;
    for (group = screen->first_group; group; group = group->next) {
        if (shell_name_equal(name, group->name)) return group;
    }
    return NULL;
}

SCREEN_STATE *shell_find_screen(const char *name)
{
    SCREEN_STATE *screen;
    if (!name) return NULL;
    for (screen = shell_screens.first; screen; screen = screen->next) {
        if (shell_name_equal(name, screen->name)) return screen;
    }
    return NULL;
}

void shell_cycle_image(SHELL_GROUP *group, uint32 forward, const MENU_SETTINGS *options)
{
    if (!group) return;
    uint32 *setting = options ? menu_setting(options, group->index) : NULL;
    SHELL_IMAGE *endpoint = forward ? group->first_image : group->last_image;
    if (endpoint) {
        sint32 count = (sint32)group->image_count;
        SHELL_IMAGE *image = group->image;
        for (sint32 visited = 0; visited < count; ++visited) {
            image = (forward ? image->next : image->previous);
            if (!image) image = endpoint;
            if (image->disabled) continue;
            group->image = image;
            if (setting) *setting = image->index;
            return;
        }
    }
    if (forward && setting) *setting = group->image->index;

    SHELL_WIDGET *widget = group->widget;
    if (widget) {
        widget = forward ? widget->next : widget->previous;
        if (!widget) widget = forward ? group->first_widget : group->last_widget;
        group->widget = widget;
    }
    SHELL_GROUP_ITEM *item = group->item;
    if (item) {
        item = forward ? item->next : item->previous;
        if (!item) item = forward ? group->first_item : group->last_item;
        group->item = item;
    }
}

static void shell_select_bound_item(SHELL_GROUP *group, sint32 selected)
{
    if (selected < 0) selected = 0;
    sint32 last = (sint32)(group->image_count - 1u);
    if (last < selected) selected = last;
    SHELL_IMAGE *image = shell_find_image(group, (uint32)selected);
    if (image) group->image = image;
}

void shell_move_selection(SCREEN_STATE *screen, uint32 forward)
{
    if (!screen) return;
    SHELL_GROUP *endpoint = forward ? screen->first_group : screen->last_group;
    if (!endpoint) return;
    sint32 count = (sint32)screen->group_count;
    SHELL_GROUP *group = screen->selected;
    for (sint32 visited = 0; visited < count; ++visited) {
        group = forward ? group->next : group->previous;
        if (!group) group = endpoint;
        if (group->disabled) continue;
        uint32 *selection = screen->selection;
        screen->selected = group;
        if (selection) *selection = group->index;
        return;
    }
}

uint32 shell_select_settings(SCREEN_STATE *screen)
{
    const MENU_SETTINGS *options = NULL;
    SHELL_GROUP *item;
    sint32 selected, last;
    FUNCTION_MARKER(0x8004D838, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    if (!strcmp(screen->name, "m_audio"))
        options = &audio_options;
    else if (!strcmp(screen->name, "m_ctrl"))
        options = control_options;
    else if (!strcmp(screen->name, "m_multopt"))
        options = &multiplayer_options;
    else if (!strcmp(screen->name, "m_video"))
        options = &video_options;

    uint32 *selection = screen->selection;
    if (selection)
    {
        selected = (sint32)*selection;
        if (selected < 0) selected = 0;
        last = (sint32)(screen->group_count - 1);
        if (last < selected) selected = last;
        item = screen->first_group;
        if (!item) return 0;
        do
        {
            if ((sint32)item->index == selected)
            {
                screen->selected = item;
                break;
            }
            item = item->next;
        } while (item);
    }
    for (item = screen->first_group; item; item = item->next)
    {
        if (options)
        {
            uint32 *setting = menu_setting(options, item->index);
            if (setting)
                shell_select_bound_item(item, (sint32)*setting);
        }
    }
    return 0;
}

const MENU_SETTINGS *control_options;

void controls_bind_player(SCREEN_STATE *screen)
{
    static const MENU_SETTINGS players[2] = {
        {{&game_settings.current_player, &game_settings.controls[0].layout,
          &game_settings.controls[0].invert_y, &game_settings.controls[0].auto_aim,
          &game_settings.controls[0].zoom, &game_settings.controls[0].auto_center,
          NULL, &game_settings.controls[0].vibration}},
        {{&game_settings.current_player, &game_settings.controls[1].layout,
          &game_settings.controls[1].invert_y, &game_settings.controls[1].auto_aim,
          &game_settings.controls[1].zoom, &game_settings.controls[1].auto_center,
          NULL, &game_settings.controls[1].vibration}}
    };
    SHELL_GROUP *first = 0;
    uint32 player;
    FUNCTION_MARKER(0x80043DF0, "SHELL.BIN");
    if (screen && (sint32)(screen->group_count - 1) >= 0)
    {
        for (first = screen->first_group; first && first->index; first = first->next) {}
    }
    player = first->image->index != 0;
    control_options = &players[player];
    shell_calibration.player = player;
    shell_select_settings(screen);
}

sint32 shell_remove_texture(SHELL_TEXTURE *node)
{
    FUNCTION_MARKER(0x8003D8ECu, "SHELL.BIN");
    if (!node) return -2;
    SHELL_TEXTURE_LIST *owner = node->owner;
    if (node->next) node->next->previous = node->previous;
    if (node->previous) node->previous->next = node->next;
    if (owner->first == node) owner->first = node->next;
    if (owner->last == node) owner->last = node->previous;
    free(node);
    --owner->count;
    return 0;
}

sint32 shell_release_textures(SHELL_TEXTURE_LIST *list)
{
    FUNCTION_MARKER(0x8003D890, "SHELL.BIN");
    if (!list) return -2;
    while (list->first) {
        if (shell_remove_texture(list->first) < 0) return -7;
    }
    free(list);
    return 0;
}

uint32 shell_release_work_buffer(void)
{
    FUNCTION_MARKER(0x8003D03Cu, "SHELL.BIN");
    shell_resources.movie_buffers[0] = NULL;
    shell_resources.movie_buffers[1] = NULL;
    free(shell_resources.work.file);
    shell_resources.work = (SHELL_DIRECTORY){0};
    return 0;
}



void shell_link_screens(void)
{
    SHELL_GROUP *group;
    SCREEN_STATE *screen, *target;
    FUNCTION_MARKER(0x8004A8BC, "SHELL.BIN");
    for (screen = shell_screens.first; screen; screen = screen->next) {
        for (group = screen->first_group; group; group = group->next) {
            const char *destination = group->destination;
            if (shell_name_equal("_no_link", destination)) continue;
            for (target = shell_screens.first; target; target = target->next) {
                if (shell_name_equal(destination, target->name)) group->target = target;
            }
        }
    }
}

uint32 controls_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80043518, "SHELL.BIN");
    shell_parse_script("global\\script\\mctrl.sst");
    screen = shell_find_screen("m_ctrl");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return (uint32)-1;
    controls_bind_player(screen);
    return 0;
}

static SHELL_GROUP *shell_group_by_index(SCREEN_STATE *screen, uint32 index)
{
    if (!screen || (sint32)(screen->group_count - 1) < (sint32)index) return NULL;
    for (SHELL_GROUP *group = screen->first_group; group; group = group->next) {
        if (group->index == index) return group;
    }
    return NULL;
}

SHELL_IMAGE *shell_find_image(SHELL_GROUP *group, uint32 index)
{
    if (!group || (sint32)index < 0 || (sint32)(group->image_count - 1) < (sint32)index) return 0;
    for (SHELL_IMAGE *image = group->first_image; image; image = image->next) {
        if (image->index == index) return image;
    }
    return 0;
}

uint32 audio_menu_create(void)
{
    SHELL_GROUP *group;
    SCREEN_STATE *screen;
    SHELL_IMAGE *item;
    uint32 index;
    FUNCTION_MARKER(0x8003D9D8, "SHELL.BIN");
    shell_parse_script("global\\script\\maudio.sst");
    screen = shell_find_screen("m_audio");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return (uint32)-1;
    SCREEN_STATE *state = screen;
    shell_screens.audio_menu_initialized = 1;
    SHELL_GROUP *option = shell_group_by_index(screen, 3);
    group = screen->layers[0];
    option->disabled = 0;
    for (index = 3; index < 5; ++index)
    {
        item = shell_find_image(group, index);
        item->hidden = 1;
    }
    state->volume_forward[0] = 1;
    state->volume_forward[1] = 1;
    return 0;
}

uint32 dwiemp_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8006CDF8, "SHELL.BIN");
    shell_parse_script("global\\script\\mdwiemp.sst");
    screen = shell_find_screen("m_dwiemp");
    shell_bind_screen(screen, NULL);
    if (!shell_enable_screen(screen, 28)) return -1;
    shell_screens.slides.bonus_page = 1;
    shell_screens.slides.bonus_mode = 0;
    return 0;
}

uint32 slide_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8006C600, "SHELL.BIN");
    shell_parse_script("global\\script\\mslide.sst");
    screen = shell_find_screen("m_slide");
    shell_bind_screen(screen, NULL);
    if (!shell_enable_screen(screen, 28)) return -1;
    shell_screens.slides.mission = 1;
    shell_screens.slides.page = 1;
    return 0;
}

uint32 postmission_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8006A888, "SHELL.BIN");
    shell_parse_script("global\\script\\mpostmis.sst");
    screen = shell_find_screen("m_postmis");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    shell_screens.postmission.saving = 0;
    return 0;
}

uint32 postmission_evaluation_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80072D38, "SHELL.BIN");
    shell_parse_script("global\\script\\mpmeval.sst");
    screen = shell_find_screen("m_pmeval");
    shell_bind_screen(screen, shell_play_anim_sound);
    shell_resources.arena_used += 28;
    if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity) return (uint32)-1;
    shell_enable_screen(screen, 0);
    return 0;
}

uint32 load_screen_create(void)
{
    FUNCTION_MARKER(0x8006D760, "SHELL.BIN");
    return progress_register_screen(1);
}

uint32 commendation_create(void)
{
    SHELL_GROUP *head, *next;
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80072038, "SHELL.BIN");
    shell_parse_script("global\\script\\mcommend.sst");
    screen = shell_find_screen("m_commend");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    head = screen->first_group;
    next = head->next;
    screen->selected = next;
    return 0;
}

uint32 evaluation_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80070960, "SHELL.BIN");
    shell_parse_script("global\\script\\meval.sst");
    screen = shell_find_screen("m_eval");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    return 0;
}

uint32 medals_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80069C68, "SHELL.BIN");
    shell_parse_script("global\\script\\mmedals.sst");
    screen = shell_find_screen("m_medals");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    return 0;
}

uint32 save_screen_create(void)
{
    FUNCTION_MARKER(0x80063E30, "SHELL.BIN");
    return progress_register_screen(0);
}

uint32 name_entry_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80074D20, "SHELL.BIN");
    shell_parse_script("global\\script\\mpname.sst");
    screen = shell_find_screen("m_pname");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return -1;
    return 0;
}

uint32 secret_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80067820, "SHELL.BIN");
    shell_parse_script("global\\script\\msecret.sst");
    screen = shell_find_screen("m_secret");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    return 0;
}

uint32 multiplayer_options_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x800687A0, "SHELL.BIN");
    shell_parse_script("global\\script\\mmultopt.sst");
    screen = shell_find_screen("m_multopt");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    return 0;
}

uint32 video_menu_create(void)
{
    SHELL_GROUP *object;
    SCREEN_STATE *screen;
    SHELL_IMAGE *image;
    FUNCTION_MARKER(0x80066830, "SHELL.BIN");
    shell_parse_script("global\\script\\mvideo.sst");
    screen = shell_find_screen("m_video");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return -1;
    object = screen->layers[0];
    image = object->first_image;
    while (image) {
        if (image->width < 4) image->hidden = 1;
        image = image->next;
    }
    video_select_sequence(screen->selected);
    return 0;
}

uint32 mission_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8004FB30, "SHELL.BIN");
    shell_parse_script("global\\script\\mmission.sst");
    screen = shell_find_screen("m_mission");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return (uint32)-1;
    return 0;
}

uint32 calibration_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8003FD60, "SHELL.BIN");
    shell_parse_script("global\\script\\mcalib.sst");
    screen = shell_find_screen("m_calib");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    return 0;
}

uint32 layout_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80042C58, "SHELL.BIN");
    shell_parse_script("global\\script\\mconfig.sst");
    screen = shell_find_screen("m_config");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    return 0;
}

uint32 briefing_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8003ECE0, "SHELL.BIN");
    shell_parse_script("global\\script\\mbrief.sst");
    screen = shell_find_screen("m_brief");
    shell_bind_screen(screen, NULL);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    return 0;
}

uint32 enigma_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80046690u, "SHELL.BIN");
    shell_parse_script("global\\script\\menigma.sst");
    screen = shell_find_screen("m_enigma");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return 0xFFFFFFFFu;
    enigma_disarm();
    return 0u;
}

uint32 uniform_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8005A720, "SHELL.BIN");
    shell_parse_script("global\\script\\munif.sst");
    screen = shell_find_screen("m_uniform");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return (uint32)-1;
    return 0;
}

uint32 options_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80056230, "SHELL.BIN");
    shell_parse_script("global\\script\\moption.sst");
    screen = shell_find_screen("m_option");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return (uint32)-1;
    return 0;
}

uint32 war_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8005C120, "SHELL.BIN");
    shell_parse_script("global\\script\\mwar.sst");
    screen = shell_find_screen("m_war");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 24)) return (uint32)-1;
    return 0;
}

uint32 play_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x80057B50, "SHELL.BIN");
    shell_parse_script("global\\script\\mplay.sst");
    screen = shell_find_screen("m_play");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 52)) return (uint32)-1;
    return 0;
}

uint32 developer_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8006FA48, "SHELL.BIN");
    shell_parse_script("global\\script\\mdev.sst");
    screen = shell_find_screen("m_dev");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 20)) return -1;
    return 0;
}

uint32 gallery_menu_create(void)
{
    SCREEN_STATE *screen;
    FUNCTION_MARKER(0x8004E3E0, "SHELL.BIN");
    shell_parse_script("global\\script\\mgal.sst");
    screen = shell_find_screen("m_gallery");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    screen->gallery_selection = (uint32)-1;
    return 0;
}

uint32 title_menu_create(void)
{
    SCREEN_STATE *screen;
    uint32 sequence, variant, saved, voice;
    FUNCTION_MARKER(0x80058928, "SHELL.BIN");
    sequence = shell_advance_sequence();
    title_menu.variant = (sequence & 1) ? 1 : 2;
    variant = title_menu.variant;
    if (variant != 1 && variant != 2) abort();
    shell_parse_script(variant == 1 ? "global\\script\\mtitle1.sst" : "global\\script\\mtitle2.sst");
    screen = shell_find_screen("m_title");
    shell_bind_screen(screen, shell_play_anim_sound);
    if (!shell_enable_screen(screen, 28)) return (uint32)-1;
    screen->title_selection = screen->first_group;
    SHELL_SOUND_BANK *sounds = shell_audio.bank;
    if (sounds) {
        saved = sounds->rate;
        sounds->rate = 0x8000;
    }
    shell_play_sample(4);
    voice = shell_audio.last_voice;
    if (sounds) sounds->rate = saved;
    title_menu.loop_voice = voice;
    if (voice == (uint32)-1) shell_audio.last_voice = (shell_audio.last_voice & 0x00FFFFFFu) | 0x01000000u;
    else shell_audio.muted[voice] = 1;
    draft_missing_call(0x8001E42C, (uint32)(sint16)voice, (uint32)0, (uint32)0);
    return 0;
}

void shell_initialize(void)
{
    PSX_RECT rectangle;
    char screen_name[64];
    const char *name;
    SCREEN_STATE *selected;
    uint32 flow, mode;
    const SHELL_DIRECTORY *scripts;
    SHELL_TEXTURE_LIST *loading_image;
    uint8 setting;
    FUNCTION_MARKER(0x8005FE04u, "SHELL.BIN");
    setting = loading_colors.to_shell[0];
    mode = shell_session.first_entry;
    shell_resources.loading.entry_color[0] = setting;
    shell_resources.loading.entry_color[1] = loading_colors.to_shell[1];
    shell_resources.loading.entry_color[2] = loading_colors.to_shell[2];
    if (mode)
    {
        rectangle.x = 0; rectangle.y = 0; rectangle.w = 1024; rectangle.h = 512;
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
    }
    /* todo: bind pending resource and subsystem adapters during final integration */
    shell_allocate_arena(0x57800u);
    shell_allocate_work_buffer(0x96000u);
    shell_init_display(0u, 0u);
    shell_set_display_mode(2u, 1u, 0u, 0u, 0u);
    if (shell_session.first_entry)
    {
        rectangle.x = 0; rectangle.y = 0; rectangle.w = 1024; rectangle.h = 512;
        ClearImage(&rectangle, 0, 0, 0);
        DrawSync(0);
        shell_start_pads();
        shell_clear_events();
        libds_initialize_native();
        shell_update_loading(0u);
    }
    else
    {
        shell_start_pads();
        shell_clear_events();
        libds_initialize_native();
        if (!shell_session.first_entry)
        {
            rectangle = (PSX_RECT){0, 0, 512, 240};
            MoveImage(&rectangle, 512, 0);
            MoveImage(&rectangle, 0, 240);
            DrawSync(0);
        }
    }
    native_movie_initialize();
    shell_audio.cd_gain = 110u; shell_audio.effect_gain = 110u;
    shell_audio.init_stereo = 1u;
    shell_audio.initial_volume = 32;
    shell_audio.effect_volume = 32;
    shell_audio.stereo = 1u; shell_audio.mute = 0u; shell_audio.serial_volume = 110u;
    memset(shell_audio.available, 1, sizeof(shell_audio.available));
    memset(shell_audio.muted, 0, sizeof(shell_audio.muted));
    shell_init_audio();
    random_seed(shell_input_sequence());
    shell_set_camera(NULL, NULL);
    scripts = shell_open_archive("data\\global.rsc", 1);
    mode = shell_session.first_entry;
    if (!mode) shell_update_loading(4u);
    shell_open_archive("data\\global2.rsc", 0);
    mode = shell_session.first_entry;
    if (mode) shell_reset_defaults();
    else
    {
        shell_update_loading(4u);
        if (shell_session.first_entry) shell_reset_defaults();
        else
        {
            movie_route.return_to_evaluation = 0u; movie_route.return_to_title = 0u;
            movie_route.from_gallery = 0u; movie_route.medals = 0u;
        }
    }
    const SHELL_ARCHIVE_ENTRY *bank_entry = shell_resource_find(scripts, "global\\sound\\Shell.VAB");
    if (!shell_session.first_entry) shell_update_loading(4u);
    shell_audio.bank = shell_load_sound_bank(bank_entry);
    shell_apply_audio();
    if (!shell_session.first_entry) shell_update_loading(4u);
    shell_apply_audio();
    shell_resources.building_screens = 1u;
    movie_screens_create();
    title_menu_create();
    developer_create();
    gallery_menu_create();
    war_menu_create();
    play_menu_create();
    uniform_menu_create();
    options_create();
    briefing_create();
    enigma_menu_create();
    controls_menu_create();
    layout_menu_create();
    mission_menu_create();
    calibration_create();
    audio_menu_create();
    if (!shell_session.first_entry) shell_update_loading(4u);
    video_menu_create();
    secret_menu_create();
    multiplayer_options_create();
    name_entry_create();
    save_screen_create();
    medals_menu_create();
    evaluation_create();
    commendation_create();
    load_screen_create();
    postmission_evaluation_create();
    postmission_create();
    slide_menu_create();
    dwiemp_menu_create();
    mode = shell_session.first_entry;
    shell_resources.building_screens = 0u;
    if (!mode) shell_update_loading(4u);
    shell_link_screens();
    mode = shell_session.first_entry;
    if (!mode) {
        shell_update_loading((uint32)4);
        mode = shell_session.first_entry;
    }
    if (mode) {
        name = "m_movie_ea";
        goto find_initial_screen;
    }
    if (shell_session.mode == 1) {
        flow = shell_session.flow;
        if (flow == 0 || flow == 3) {
            uint32 group, stage;
            if (mission_result.success == 0) {
                name = "m_pmeval";
                goto find_initial_screen;
            }
            group = shell_session.mission;
            stage = shell_session.stage;
            if ((sint32)(stage + 1) < (sint32)missions[group].stage_count) {
                if (stage != 1 || group != 7) {
                    name = "m_pmeval";
                    goto find_initial_screen;
                }
                name = "m_movie_g7";
                selected = shell_find_screen(name);
            } else {
                memset(screen_name, 0, sizeof(screen_name));
                group = shell_session.mission;
                snprintf(screen_name, sizeof(screen_name), "m_movie_g%d", (sint32)(group + 1));
                selected = shell_find_screen(screen_name);
            }
            shell_screens.active = selected;
            movie_route.return_to_evaluation = 1;
            goto initial_screen_selected;
        }
    }
    if (shell_session.mode == 3) {
        flow = shell_session.flow;
        if (flow == 0 || flow == 3) {
            name = "m_pmeval";
            goto find_initial_screen;
        }
    }
    if (shell_session.mode == 2) {
        flow = shell_session.previous_flow;
        shell_session.flow = flow;
        name = "m_play";
    } else name = "m_title";
find_initial_screen:
    selected = shell_find_screen(name);
    shell_screens.active = selected;
initial_screen_selected:
    shell_release_work_buffer();
    shell_allocate_work_buffer(0x83400u);
    if (shell_session.first_entry) {
        progress_new_campaign();
        if (shell_session.first_entry) goto force_initial_resources_release;
    }
    shell_update_loading((uint32)4);
    if (shell_session.first_entry) {
force_initial_resources_release:
        loading_image = shell_resources.loading.images[0];
        shell_session.first_entry = 0;
        shell_release_textures(loading_image);
        loading_image = shell_resources.loading.images[1];
        shell_release_textures(loading_image);
        shell_resources.loading.images[1] = 0;
        shell_resources.loading.images[0] = 0;
    } else {
        if (shell_resources.loading.use_mgs) {
            loading_image = shell_resources.loading.images[0];
            shell_release_textures(loading_image);
            loading_image = shell_resources.loading.images[1];
            shell_release_textures(loading_image);
            shell_resources.loading.images[1] = 0;
            shell_resources.loading.images[0] = 0;
        }
        if (!shell_session.first_entry) shell_update_loading((uint32)4);
    }
    shell_resources.loading.initial = 0u;
    shell_update_loading(1u);
}

uint32 shell_run(void)
{
    SHELL_FRAME *frame;
    uint32 *ordering_table;
    FUNCTION_MARKER(0x8005FC28, "SHELL.BIN");
    if (shell_session.first_entry != 0) shell_resources.loading.use_mgs = 0;
    shell_initialize();
    shell_screens.exit_requested = 0;
    for (;;) {
        uint32 alternate = shell_display.page == 0;
        shell_display.page = alternate;
        shell_display.current = &shell_display.frames[alternate];
        frame = shell_display.current;
        ordering_table = frame->primary_ot;
        ClearOTagR(ordering_table, 0x600);
        if (shell_display.secondary_enabled != 0) {
            frame = shell_display.current;
            ordering_table = frame->secondary_ot;
            if (ordering_table != 0)
                ClearOTagR(ordering_table, 0x600);
        }
        shell_poll_input();
        shell_renderer.rejected_faces = 0;
        shell_renderer.submitted_faces = 0;
        uint8 stop = shell_screens.exit_requested;
        ++shell_screens.frames;
        if (stop || shell_run_screen() == 1) break;
        frame = shell_display.current;
        shell_display.draw_sync = DrawSync(0);
        shell_flush_uploads();
        shell_display.vertical_sync = VSync(2);
        PutDispEnv(&frame->display);
        PutDrawEnv(&frame->draw);
        ordering_table = frame->primary_ot;
        DrawOTag(&ordering_table[1535]);
        shell_free_retired_packets();
    }
    shell_shutdown();
    return 0;
}

void title_menu_update_availability(SCREEN_STATE *screen)
{
    uint32 mode = title_menu.initial_selection;
    SHELL_GROUP *item = screen->first_group;
    const SCREEN_STATE *state = screen;
    FUNCTION_MARKER(0x80058FE0, "SHELL.BIN");
    if (!state || !state->has_layout || mode >= 2) abort();
    for (uint32 index = 0; item; ++index) {
        if (index >= 7) abort();
        item->disabled = state->layout.title_enabled[mode][index] == 0;
        item = item->next;
    }
}

static void shell_prepare_screen_resource(const SHELL_DIRECTORY *resource, SCREEN_STATE *screen)
{
    const SHELL_DIRECTORY *shared = shell_resources.shared.size ? &shell_resources.shared : NULL;
    shell_load_backgrounds(screen, resource, shared);
    shell_load_groups(screen, resource, shared);
    shell_load_animations(screen, resource, shared);
    SCREEN_STATE *phases = screen;
    phases->enter = 0;
    phases->leave = 0;
    phases->draw = 1;
    phases->event = 1;
    phases->input = 1;
    shell_select_settings(screen);
    screen_transition.duration = 6;
    draft_missing_call(0x8004DD9C);
}

void shell_load_screen_resource(SCREEN_STATE *screen, const char *name, uint8 generated_path)
{
    const SHELL_DIRECTORY *resource = NULL;
    FUNCTION_MARKER(0x8004E0BC, "SHELL.BIN");
    if (name) {
        if (generated_path) {
            /* generated paths skip the allocator error on a failed read */
            resource = native_load_shell_resource(name, &shell_resources.work);
            if (!resource) shell_resources.archive_error = -3;
        } else {
            resource = shell_open_archive(name, 1);
        }
    }
    shell_prepare_screen_resource(resource, screen);
}

void title_menu_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *item;
    uint32 initial_mode, selection, variant, voice;
    static const VECTOR camera_position = {0, 0, -1000, 0};
    sint32 volume, random;
    FUNCTION_MARKER(0x80058CC8, "SHELL.BIN");
    shell_screens.postmission.saving = 0;
    title_menu.idle_frames = 0x3c0;
    title_menu.demo_requested = 0;
    initial_mode = shell_session.flow;
    selection = initial_mode == 4;
    title_menu.initial_selection = selection;
    item = shell_group_by_index(screen, selection);
    screen->selected = item;
    title_menu_update_availability(screen);
    variant = title_menu.variant;
    if (variant != 1 && variant != 2) abort();
    shell_load_screen_resource(screen, variant == 1 ? "data\\scr1\\mtitle1.rsc" : "data\\scr1\\mtitle2.rsc", 0);
    title_menu.developer_requested = 0;
    shell_set_camera(&camera_position, NULL);
    voice = title_menu.loop_voice;
    if (voice == (uint32)-1) shell_audio.last_voice = (shell_audio.last_voice & 0x00FFFFFFu) | 0u;
    else shell_audio.muted[voice] = 0;
    volume = (sint16)(game_settings.effects_volume * 21);
    draft_missing_call(0x8001E42C, (uint32)(sint16)voice, (uint32)volume, (uint32)volume);
    random = random_next();
    title_menu.sample_pair_delay = random % 300 + 150;
    random = random_next();
    title_menu.pitch_sample_delay = random % 300 + 150;
    random = random_next();
    title_menu.waiting_for_voice = 0;
    title_menu.sample_zero_delay = random % 300 + 150;
}

uint32 shell_load_image(SHELL_IMAGE *image, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback)
{
    SHELL_TEXTURE_LIST *texture;
    uint32 bytes;
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    sint32 mode;
    FUNCTION_MARKER(0x8004B10C, "SHELL.BIN");
    if (shell_name_equal(image->name, "NULL")) {
        image->texture = 0;
        return 0;
    }
    shared = fallback ? (!primary || (secondary && image->shared)) : image->shared != 0;
    const SHELL_DIRECTORY *directory = shared ? secondary : primary;
    entry = shell_resource_find(directory && directory->count ? directory : NULL, image->name);
    if (!entry) return -7;
    if (image->translucent)
        mode = (sint16)(image->blend_mode | 4);
    else
        mode = 8;
    bytes = entry->size;
    texture = shell_load_textures(entry->data, bytes, mode);
    image->texture = texture;
    return image->texture ? 0 : -7;
}

static uint32 shell_load_group_assets(SHELL_GROUP *group, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_IMAGE *item;
    uint32 result;
    for (item = group->first_image; item; item = item->next)
    {
        result = shell_load_image(item, primary, secondary, 0);
        if ((sint32)result < 0) return result;
    }
    for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
    {
        result = shell_load_widget(widget, primary, secondary, 0);
        if ((sint32)result < 0) return result;
    }
    return 0u;
}

uint32 shell_load_backgrounds(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *item;
    uint32 offset, result;
    FUNCTION_MARKER(0x8004B974u, "SHELL.BIN");
    if (!screen || (!primary && !secondary)) return (uint32)-2;
    /* Preserve image lists before widget lists across both fixed groups */
    for (offset = 0; offset < 2; ++offset)
    {
        group = screen->layers[offset];
        if (!group) continue;
        for (item = group->first_image; item; item = item->next)
        {
            result = shell_load_image(item, primary, secondary, 1);
            if ((sint32)result < 0) return result;
        }
    }
    for (offset = 0; offset < 2; ++offset)
    {
        group = screen->layers[offset];
        if (!group) continue;
        for (SHELL_WIDGET *widget = group->first_widget; widget; widget = widget->next)
        {
            result = shell_load_widget(widget, primary, secondary, 1);
            if ((sint32)result < 0) return result;
        }
    }
    return 0u;
}

uint32 shell_load_groups(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *item;
    uint32 result;
    FUNCTION_MARKER(0x8004C21Cu, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (group = screen->first_group; group; group = group->next)
    {
        if (group->single_widget) {
            result = shell_load_widget(group->single_widget, primary, secondary, 0);
            if ((sint32)result < 0) return result;
        }
        item = group->single_image;
        if (item) {
            result = shell_load_image(item, primary, secondary, 0);
            if ((sint32)result < 0) return result;
        }
        result = shell_load_group_assets(group, primary, secondary);
        if ((sint32)result < 0) return result;
    }
    return 0u;
}

void shell_widget_parameters(const SHELL_WIDGET *widget, SHELL_TRANSFORM *parameters, uint8 color[4])
{
    FUNCTION_MARKER(0x8004AAA4, "SHELL.BIN");
    const WIDGET_LIGHTING *lighting = &widget->lighting[widget->lighting_index];
    memset(parameters, 0, sizeof(*parameters));
    memcpy(&parameters->position, widget->position, sizeof(widget->position));
    parameters->angles.vx = (sint16)widget->rotation[0];
    parameters->angles.vy = (sint16)widget->rotation[1];
    parameters->angles.vz = (sint16)widget->rotation[2];
    memcpy(color, lighting->color, 3);
    for (uint32 row = 0; row < 3; ++row) {
        for (uint32 column = 0; column < 3; ++column) {
            parameters->lighting.light.m[row][column] = (sint16)(0u - lighting->directions[row * 3 + column]);
            parameters->lighting.color.m[column][row] = (sint16)lighting->matrix[row][column];
        }
    }
    memcpy(parameters->lighting.ambient, lighting->ambient, 3);
}

uint32 shell_load_widget(SHELL_WIDGET *widget, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary, uint8 fallback)
{
    SHELL_TEXTURE_LIST *texture;
    const SHELL_DIRECTORY *directory;
    SHELL_MODEL *model;
    uint32 flags, bytes, mode, depth_bias;
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    SHELL_TRANSFORM parameters;
    uint8 color[4];
    FUNCTION_MARKER(0x8004AC98, "SHELL.BIN");
    if (!shell_name_equal(widget->texture_name, "NULL")) {
        shared = fallback ? (!primary || (secondary && widget->shared_texture)) : widget->shared_texture != 0;
        directory = shared ? secondary : primary;
        entry = shell_resource_find(directory && directory->count ? directory : NULL, widget->texture_name);
        if (!entry) return -7;
        mode = widget->texture_mode ? 4 : 8;
        bytes = entry->size;
        texture = shell_load_textures(entry->data, bytes, mode);
        widget->texture = texture;
        if (!widget->texture) return -7;
    }
    if (!shell_name_equal(widget->second_texture_name, "NULL")) {
        shared = fallback ? (!primary || (secondary && widget->shared_texture)) : widget->shared_texture != 0;
        directory = shared ? secondary : primary;
        entry = shell_resource_find(directory && directory->count ? directory : NULL, widget->second_texture_name);
        if (!entry) return -7;
        bytes = entry->size;
        texture = shell_load_textures(entry->data, bytes, 4);
        widget->second_texture = texture;
        if (!texture) return -7;
    }
    if (shell_name_equal(widget->model_name, "NULL")) return 0;
    shared = fallback ? (!primary || (secondary && widget->shared_model)) : widget->shared_model != 0;
    directory = shared ? secondary : primary;
    entry = shell_resource_find(directory && directory->count ? directory : NULL, widget->model_name);
    if (!entry) return -7;
    shell_widget_parameters(widget, &parameters, color);
    /* legacy repair: the original fourth color byte has no producer */
    color[3] = 0;
    if (widget->texture_mode) widget->flags = widget->flags | 64;
    flags = (sint16)widget->flags;
    depth_bias = widget->depth_bias;
    model = shell_create_model(entry->data, entry->size, &parameters, flags, color, depth_bias);
    widget->model = model;
    if (!model) return -7;
    if ((widget->flags & 63) == 6)
        shell_prepare_blended_faces(model, widget->second_texture);
    return 0;
}

uint32 shell_load_animations(SCREEN_STATE *screen, const SHELL_DIRECTORY *primary, const SHELL_DIRECTORY *secondary)
{
    SHELL_ANIM_ITEM *item;
    const char *name;
    SHELL_TEXTURE_LIST *texture;
    uint32 bytes;
    SHELL_MODEL *model, *copy;
    uint8 shared;
    const SHELL_ARCHIVE_ENTRY *entry;
    sint32 flags;
    FUNCTION_MARKER(0x8004B2DC, "SHELL.BIN");
    if (!screen || (!primary && !secondary)) return -2;
    if (!screen->animations.first) return 2;
    for (item = screen->animations.first; item; item = item->next) {
        name = item->texture_name;
        if (strcmp(name, "NULL") != 0) {
            shared = !primary || (secondary && item->shared);
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_resource_find(directory && directory->count ? directory : NULL, name);
            if (!entry) return -7;
            flags = (item->flags & 0x40) || item->draw_copy ? 4 : 8;
            bytes = entry->size;
            texture = shell_load_textures(entry->data, bytes, flags);
            item->texture = texture;
            if (!item->texture) return -7;
        }
        name = item->second_texture_name;
        if (strcmp(name, "NULL") != 0) {
            shared = !primary || (secondary && item->shared);
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_resource_find(directory && directory->count ? directory : NULL, name);
            if (!entry) return -7;
            bytes = entry->size;
            texture = shell_load_textures(entry->data, bytes, 4);
            item->second_texture = texture;
            if (!texture) return -7;
        }
        name = item->model_name;
        if (strcmp(name, "NULL") != 0) {
            shared = !primary || (secondary && item->shared);
            const SHELL_DIRECTORY *directory = shared ? secondary : primary;
            entry = shell_resource_find(directory && directory->count ? directory : NULL, name);
            if (!entry) return -7;
            flags = (sint16)item->flags;
            model = shell_create_animated_model(entry->data, entry->size, (sint16)flags);
            item->model = model;
            if (!model) return -7;
            if ((item->flags & 0x3F) == 6)
                shell_prepare_blended_faces(model, item->second_texture);
            model = item->model;
            model->depth_bias = item->depth_bias;
            if (item->draw_copy) {
                flags = (sint16)((uint16)item->flags | 0x40);
                copy = shell_create_animated_model(entry->data, entry->size, (sint16)flags);
                item->copy = copy;
                if (!copy) return -7;
                memcpy(&copy->transform.scale, item->copy_transform, sizeof(item->copy_transform));
                copy->transform.scaled = 1;
                copy->depth_bias = item->depth_bias;
                if ((item->flags & 0x3F) == 6)
                    shell_prepare_blended_faces(copy, item->second_texture);
            }
        }
        shell_prepare_animation(item->animation);
    }
    return 0;
}
