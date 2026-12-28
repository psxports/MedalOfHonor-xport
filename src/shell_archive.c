#include "shell_archive.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

#include "assets.h"
#include "diagnostics.h"
#include "graphics.h"

typedef struct SHELL_TIM SHELL_TIM;

static const SHELL_DIRECTORY *shell_read_archive_file(const char *name, SHELL_DIRECTORY *directory);

SHELL_RESOURCES shell_res;
SHELL_DISPLAY shell_disp;

sint32 shell_release_shared_archive(void)
{
    FUNCTION_MARKER(0x8005F5E4, "SHELL.BIN");
    if (!shell_res.shared.file)
        return -2;
    free(shell_res.shared.file);
    shell_res.shared = (SHELL_DIRECTORY){0};
    return 0;
}

static const SHELL_DIRECTORY *shell_load_archive_file(const char *name, uint8 reuse_buffer)
{
    FUNCTION_MARKER(0x8003D078, "SHELL.BIN");
    return shell_read_archive_file(name, reuse_buffer ? &shell_res.work : &shell_res.shared);
}

static const SHELL_DIRECTORY *shell_read_archive_file(const char *name, SHELL_DIRECTORY *directory)
{
    FUNCTION_MARKER(0x8003D0B4, "SHELL.BIN");
    const SHELL_DIRECTORY *loaded = shell_load_res_directory(name, directory);
    if (!loaded)
        shell_res.allocation_error = -2;
    return loaded;
}

static uint32 res_file_size(FILE *file, uint32 filename)
{
    uint32 size;
    long len;
    if (!asset_reader.ready)
        runtime_error("Native files are not initialized", filename);
    asset_reader.status = -1;
    if (!file)
        runtime_error("Cannot open resource file", filename);
    if (fseek(file, 0, SEEK_END) || (len = ftell(file)) < 0 || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        runtime_error("Cannot determine resource size", filename);
    }
    size = (uint32)len;
    if (size > 0x7FFFF000)
    {
        fclose(file);
        runtime_error("Resource file too large", filename);
    }
    return size;
}

const SHELL_DIRECTORY *shell_load_res_directory(const char *filename, SHELL_DIRECTORY *directory)
{
    FILE *file = open_host_asset(filename);
    directory->count = 0;
    directory->size = 0;
    uint32 size = res_file_size(file, 0);
    uint32 required = size + 1;
    if (!size || directory->file && (sint32)directory->capacity < (sint32)required)
    {
        fclose(file);
        return NULL;
    }
    if (!directory->file)
    {
        directory->file = malloc(required);
        if (!directory->file)
        {
            fclose(file);
            return NULL;
        }
        directory->capacity = required;
    }
    uint8 *archive = directory->file;
    if (asset_read(file, archive, size) != size)
    {
        fclose(file);
        runtime_error("Short resource file read", 0);
    }
    fclose(file);
    uint32 count;
    if (size < 72)
        runtime_error("Short shell archive header", size);
    memcpy(&count, archive + 64, sizeof(count));
    if (count > sizeof(directory->entries) / sizeof(directory->entries[0]) || count > (size - 72) / 80)
        runtime_error("Invalid shell archive directory", count);
    for (uint32 i = 0; i < count; ++i)
    {
        uint8 *entry_bytes = archive + 72 + 80 * i;
        SHELL_ARCHIVE_ENTRY *entry = &directory->entries[i];
        uint32 offset;
        memcpy(entry->name, entry_bytes, sizeof(entry->name));
        memcpy(&entry->size, entry_bytes + 68, sizeof(entry->size));
        memcpy(&offset, entry_bytes + 72, sizeof(offset));
        if (!memchr(entry->name, 0, sizeof(entry->name)) || offset < 72 + count * 80 || offset > size || entry->size > size - offset)
            runtime_error("Invalid shell archive entry", i);
        entry->data = archive + offset;
    }
    directory->count = count;
    directory->size = size;
    archive[0] = 0;
    return directory;
}

sint32 shell_allocate_work_buffer(uint32 bytes)
{
    FUNCTION_MARKER(0x8003CFD8, "SHELL.BIN");
    SHELL_DIRECTORY *work = &shell_res.work;
    if (work->file)
        return -8;
    work->file = calloc(bytes, 1);
    if (!work->file)
        return -7;
    work->capacity = bytes;
    return 0;
}

const SHELL_DIRECTORY *shell_open_archive(const char *filename, uint8 work_buffer)
{
    const SHELL_DIRECTORY *directory;
    FUNCTION_MARKER(0x8005F580, "SHELL.BIN");
    directory = shell_load_archive_file(filename, work_buffer);
    if (!directory)
        shell_res.archive_error = -3;
    return directory;
}

const SHELL_ARCHIVE_ENTRY *shell_res_find(const SHELL_DIRECTORY *directory, const char *name)
{
    FUNCTION_MARKER(0x8005F614, "SHELL.BIN");
    if (!directory || !name)
    {
        shell_res.archive_error = -2;
        return NULL;
    }
    for (uint32 i = 0; i < directory->count; ++i)
    {
        const SHELL_ARCHIVE_ENTRY *entry = &directory->entries[i];
        uint32 j = 0;
        while (entry->name[j] && game_lowercase((uint8)entry->name[j]) == game_lowercase((uint8)name[j]))
        {
            ++j;
        }
        if (!entry->name[j] && !name[j])
            return entry;
    }
    shell_res.archive_error = 1;
    return NULL;
}

uint32 shell_release_work_buffer(void)
{
    FUNCTION_MARKER(0x8003D03C, "SHELL.BIN");
    shell_res.movie_buffers[0] = NULL;
    shell_res.movie_buffers[1] = NULL;
    free(shell_res.work.file);
    shell_res.work = (SHELL_DIRECTORY){0};
    return 0;
}

struct SHELL_TIM
{
    PSX_RECT pal, image;
    uint8 *colors, *pix;
    uint32 mode, pal_bytes, pixel_bytes;
};

_Static_assert(sizeof(PSX_RECT) == 8, "TIM rectangle");

void shell_flush_uploads(void)
{
    if (!shell_disp.queue_enabled)
        return;
    for (uint32 i = 0; (sint32)i < (sint32)shell_disp.queued; ++i)
    {
        if (i >= shell_disp.capacity)
            abort();
        const SHELL_UPLOAD *upload = &shell_disp.queue[i];
        if (gpu_load_image_span(&upload->area, upload->pix, upload->bytes) < 0)
            abort();
    }
    shell_disp.queued = 0;
}

static uint32 shell_decode_tim(uint8 *tim_bytes, uint32 bytes, SHELL_TIM *tim)
{
    GpuTimImage decoded;
    FUNCTION_MARKER(0x800767E0, "SHELL.BIN");
    if (bytes < 20 || !gpu_read_tim_body(tim_bytes + 4, bytes - 4, &decoded))
        abort();
    uint32 offset = (uint32)(decoded.pixel_data - tim_bytes);
    tim->mode = decoded.mode;
    if (decoded.mode & 8)
    {
        if (offset < 32)
            abort();
        tim->pal = decoded.clut;
        tim->colors = tim_bytes + (decoded.clut_data - tim_bytes);
        tim->pal_bytes = offset - 32;
    }
    tim->image = decoded.pixels;
    uint32 words = (uint32)(uint16)tim->image.w * (uint16)tim->image.h;
    if (words > (bytes - offset) / 2)
        abort();
    tim->pix = tim_bytes + offset;
    tim->pixel_bytes = words * 2;
    return offset + tim->pixel_bytes;
}

static SHELL_TEXTURE *shell_append_tex(SHELL_TEXTURE_LIST *list)
{
    FUNCTION_MARKER(0x8003D500, "SHELL.BIN");
    if (!list)
    {
        shell_res.tex_error = -2;
        return NULL;
    }
    SHELL_TEXTURE *tex = calloc(1, sizeof(*tex));
    if (!tex)
    {
        shell_res.tex_error = -4;
        return NULL;
    }
    tex->prev = list->last;
    if (list->last)
        list->last->next = tex;
    else
        list->first = tex;
    list->last = tex;
    ++list->count;
    tex->owner = list;
    return tex;
}

static sint32 shell_upload_tex(SHELL_TEXTURE *tex, uint32 flags, uint8 *tim_bytes, uint32 bytes, uint32 *consumed)
{
    SHELL_TIM tim = {0};
    FUNCTION_MARKER(0x8003D594, "SHELL.BIN");
    *consumed = shell_decode_tim(tim_bytes, bytes, &tim);
    tex->mode = tim.mode;
    uint32 depth = tim.mode & 7;
    uint32 blend = flags & 4 ? flags & 3 : 0;
    tex->depth = depth;
    tex->blend = flags & 4 ? blend : 8;
    if (depth >= 5)
        return -5;
    uint32 scale = depth == 0 ? 4 : depth == 1 ? 2 : 1;
    uint32 count = depth == 0 ? 16 : depth == 1 ? 256 : tim.pixel_bytes / 2;
    if (depth < 2 && tim.pal_bytes < count * 2)
        abort();
    if (flags & 4)
    {
        uint8 *colors = depth < 2 ? tim.colors : tim.pix;
        for (uint32 i = 0; i < count; ++i)
        {
            uint16 color;
            memcpy(&color, colors + i * 2, 2);
            if (color)
                color |= 0x8000;
            memcpy(colors + i * 2, &color, 2);
        }
    }
    if (depth < 2)
    {
        tex->clut = depth == 1 ? upload_pal_256(tim.colors, tim.pal.x, tim.pal.y) : upload_pal_16(tim.colors, tim.pal.x, tim.pal.y);
    }
    tex->width = (uint16)tim.image.w * scale;
    if (gpu_load_image_span(&tim.image, tim.pix, tim.pixel_bytes) < 0)
        abort();
    DrawSync(0);
    sint32 x = tim.image.x, y = tim.image.y;
    tex->x = tim.image.x;
    tex->y = tim.image.y;
    tex->page = GetTPage(depth, blend, x, y);
    tex->height = (uint16)tim.image.h;
    sint32 v = y - y / 256 * 256;
    sint32 bottom = (v & 255) + (sint32)tex->height - 1;
    if (bottom > 255)
        bottom = 255;
    sint32 u = (sint32)scale * (sint16)(x - x / 64 * 64);
    sint32 right = (u & 255u) + tex->width - 1;
    if (right > 255)
        right = 255;
    tex->uv[0] = tex->uv[4] = (uint8)u;
    tex->uv[1] = tex->uv[3] = (uint8)v;
    tex->uv[2] = tex->uv[6] = (uint8)right;
    tex->uv[5] = tex->uv[7] = (uint8)bottom;
    return 0;
}

static SHELL_TEXTURE_LIST *shell_load_tex_list(uint8 *tim_bytes, uint32 flags, uint32 bytes)
{
    FUNCTION_MARKER(0x8003D3E8, "SHELL.BIN");
    SHELL_TEXTURE_LIST *list = calloc(1, sizeof(*list));
    if (!list)
    {
        shell_res.tex_error = -4;
        return NULL;
    }
    for (;;)
    {
        uint32 consumed;
        SHELL_TEXTURE *tex = shell_append_tex(list);
        if (!tex)
            break;
        sint32 error = shell_upload_tex(tex, (uint32)(sint32)(sint16)flags, tim_bytes, bytes, &consumed);
        if (error < 0)
        {
            shell_res.tex_error = error;
            break;
        }
        if ((sint32)consumed >= (sint32)bytes)
            return list;
        bytes -= consumed;
        tim_bytes += consumed;
    }
    shell_release_textures(list);
    return NULL;
}

SHELL_TEXTURE_LIST *shell_load_textures(uint8 *tim_bytes, uint32 bytes, uint32 flags)
{
    FUNCTION_MARKER(0x8003D3A0, "SHELL.BIN");
    if (!tim_bytes)
    {
        shell_res.tex_error = -2;
        return NULL;
    }
    return shell_load_tex_list(tim_bytes, (uint32)(sint32)(sint16)flags, bytes);
}

static sint32 shell_remove_tex(SHELL_TEXTURE *node)
{
    FUNCTION_MARKER(0x8003D8EC, "SHELL.BIN");
    if (!node)
        return -2;
    SHELL_TEXTURE_LIST *owner = node->owner;
    if (node->next)
        node->next->prev = node->prev;
    if (node->prev)
        node->prev->next = node->next;
    if (owner->first == node)
        owner->first = node->next;
    if (owner->last == node)
        owner->last = node->prev;
    free(node);
    --owner->count;
    return 0;
}

sint32 shell_release_textures(SHELL_TEXTURE_LIST *list)
{
    FUNCTION_MARKER(0x8003D890, "SHELL.BIN");
    if (!list)
        return -2;
    while (list->first)
    {
        if (shell_remove_tex(list->first) < 0)
            return -7;
    }
    free(list);
    return 0;
}
