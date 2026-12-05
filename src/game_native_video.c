#include "batch.h"
#include "game_shell_signatures.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

void native_movie_initialize(void)
{
    CdlATV volume = {127, 127, 127, 127};
    uint8 response[8];
    w_u32(0x8007BB94, 0);
    w_u32(0x8007BB98, 0);
    w_u32(0x8007BB8C, 0);
    CdControl(CdlDemute, NULL, response);
    CdMix(&volume);
}

void native_render_movie_screen(uint32 screen)
{
    uint32 volume, group, item, descriptor;
    volume = r_u32(0x80038654) << 5;
    if ((volume & 0xFFE0) >= 128) volume = 127;
    group = r_u32(screen + 0x40);
    if (screen && group)
    {
        item = r_u32(group + 0xA4);
        while (item)
        {
            /* shared playback owns clearing, without copying private padding */
            descriptor = item + 0x24;
            w_u16(descriptor, 0);
            w_u16(descriptor + 4, 320);
            w_u16(descriptor + 6, 0);
            w_u16(descriptor + 8, 0);
            w_u16(descriptor + 0x0A, 320);
            w_u16(descriptor + 0x0C, 240);
            w_u32(descriptor + 0x10, 0x7FFFFFFF);
            w_u32(descriptor + 0x14, 0x00020400);
            w_u16(descriptor + 0x18, volume);
            w_u32(descriptor + 0x1C, 0x80042BAC);
            w_u8(descriptor + 0x20, 0);
            w_u16(descriptor + 0x22, 512);
            w_u16(descriptor + 0x24, 0);
            item = r_u32(item + 0x54);
        }
    }
    sub_80063188(127, r_u32(0x80038650) == 1);
    w_u8(0x8007BB58, 127);
    if ((sint32)shell_sub_8004BDB4(screen) < 0)
        draft_fail_fast("Movie screen service failed", screen);
}

static sint32 movie_run(uint32 media, uint32 last_frame,
    const XportFmvPlayback *playback, sint32 serial_volume)
{
    char path[260];
    uint32 i;
    uint32 *saved_vram;
    sint32 result;
    PSX_RECT video_area = {0, 0, 960, 480};
    SpuCommonAttr saved_audio = {0}, movie_audio = {0};
    SpuReverbControl saved_control;
#if !defined(AP_WEB)
    size_t movie_bytes;
#endif
    if (media == 0u) return -3;
    while (r_u8(media) == 0x5Cu || r_u8(media) == '/') ++media;
    memcpy(path, "DATA/", 5u);
    for (i = 0u; i < sizeof(path) - 5u; ++i) {
        uint8 byte = r_u8(media + i);
        if (byte == 0u || byte == ';') break;
        if (byte >= 'a' && byte <= 'z') byte -= 'a' - 'A';
        path[i + 5u] = byte == 0x5Cu ? '/' : byte;
    }
    if (i == 0u || i == sizeof(path) - 5u) return -3;
    path[i + 5u] = 0;
#if defined(AP_WEB)
    if (!strcmp(path, "DATA/MOVIE/INTRO/EA_LOGO.STR") ||
        !strcmp(path, "DATA/MOVIE/INTRO/DWI.STR")) {
#if 0
        return xport_fmv_play_configured(path, last_frame, 0, playback);
#else
        return 1;
#endif
    }
#endif
#if !defined(AP_WEB)
    if (!xport_file_size(path, &movie_bytes) || !movie_bytes) return -3;
#endif
    saved_vram = malloc(960u * 480u * sizeof(uint16));
    if (saved_vram == NULL) return -1;
    StoreImage(&video_area, saved_vram);
#if defined(AP_WEB)
    web_music_suspend(1);
#endif
    SpuGetCommonAttr(&saved_audio);
    spu_reverb_export(&saved_control);
    saved_audio.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    saved_audio.cd.mix = (sint32)(saved_control.control & 1u);
    if (serial_volume < 0) {
        movie_audio.mask = saved_audio.mask;
        movie_audio.cd.volume.left = movie_audio.cd.volume.right =
            (sint16)(r_u32(0x80038654u) >= 4u ? 0x3FFFu : r_u32(0x80038654u) * 4096u);
        movie_audio.cd.mix = 1;
        SpuSetCommonAttr(&movie_audio);
    } else {
        SsSetSerialVol(0, serial_volume, serial_volume);
    }
    result = xport_fmv_play_configured(path, last_frame, 0, playback);
    SpuSetCommonAttr(&saved_audio);
    LoadImagePSX(&video_area, saved_vram);
    free(saved_vram);
#if defined(AP_WEB)
    web_music_suspend(0);
#endif
    return result == 1 || result == 2 ? result : -1;
}

typedef struct
{
    uint32 mode, width, x, y, image_width, image_height;
    uint32 pending, overlay, number;
    uint32 *border;
} MovieContext;

static sint32 movie_frame(void *opaque, uint32 number)
{
    MovieContext *context = opaque;
    uint32 callback = r_u32(0x8007BB8Cu);
    PSX_RECT source = {512, 0, 320, 240};
    context->number = number;
    context->pending = 1u;
    context->overlay = callback != 0u;
    if (callback == 0u) return 1;
    /* TODO add adapters for other original movie overlay callbacks */
    if (callback != 0x80042A88u || context->mode != 0u || context->width != 320u ||
        context->x != 0u || context->y != 0u || context->image_width != 320u || context->image_height != 240u)
        draft_fail_fast("Missing movie overlay adapter", callback);
    if (context->border == NULL) context->border = malloc(320u * 240u * sizeof(uint16));
    if (context->border == NULL) return -1;
    StoreImage(&source, context->border);
    return 1;
}

static sint32 movie_strip(void *opaque, uint32 word_x, uint8 *rgb, uint32 rows)
{
    MovieContext *context = opaque;
    const uint8 *source = (const uint8 *)context->border;
    uint32 x, y, first;
    if (context->overlay == 0u) return 1;
    if (rows != 240u || word_x > 456u || word_x % 24u != 0u || source == NULL) return -1;
    first = word_x / 24u * 16u;
    for (y = 0u; y < rows; ++y) {
        for (x = 0u; x < 16u; ++x) {
            uint32 column = first + x;
            if (y < 39u || y >= 208u || column < 49u || column >= 275u) {
                uint32 offset = (y * 320u + column) * 2u;
                uint32 color = source[offset] | ((uint32)source[offset + 1u] << 8);
                uint32 red = color & 31u;
                uint32 green = (color >> 5) & 31u;
                uint32 blue = (color >> 10) & 31u;
                rgb[y * 48u + x * 3u] = (red << 3) | (red >> 2);
                rgb[y * 48u + x * 3u + 1u] = (green << 3) | (green >> 2);
                rgb[y * 48u + x * 3u + 2u] = (blue << 3) | (blue >> 2);
            }
        }
    }
    return 1;
}

static uint32 movie_buttons(void *opaque, sint32 controller)
{
    MovieContext *context = opaque;
    uint32 callback, result;

    if (context->pending == 0u || !xport_fmv_ready()) return 0u;
    context->pending = 0u;
    callback = r_u32(0x8007BB78u);
    if (callback == 0u) return 0u;
    result = callback == 0x80042BACu ? shell_sub_80042BAC() : draft_indirect_call(callback);
    return result == 2u ? PADRdown : 0u;
}



sint32 native_play_movie_original(uint32 media)
{
    MovieContext context = {0};
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    uint32 final_frame;
    sint32 volume, result;
    w_u32(0x8007BB84u, 0u);
    context.mode = r_u16(0x8007BB5Cu);
    context.width = r_u16(0x8007BB60u);
    context.x = r_u16(0x8007BB62u);
    context.y = r_u16(0x8007BB64u);
    context.image_width = r_u16(0x8007BB66u);
    context.image_height = r_u16(0x8007BB68u);
    final_frame = r_u32(0x8007BB6Cu);
    /* TODO add the bounded final-frame export adapter when requested */
    if (r_u8(0x8007BB7Cu) != 0u) draft_fail_fast("Missing movie final-frame export adapter", media);
    if (context.mode > 1u || context.width == 0u || context.width > 640u || (context.width & 15u) ||
        context.x > context.width || context.y >= 240u || context.image_width == 0u ||
        context.image_width > context.width - context.x || (context.image_width & 15u) ||
        context.image_height == 0u || context.image_height > 240u - context.y)
        return -1;
    presentation.width = context.width;
    presentation.height = 240u;
    presentation.video_x = context.x;
    presentation.video_y = context.y;
    presentation.screen_height = 240u;
    presentation.controllers = 1u;
    presentation.skip_buttons = PADRdown;
    presentation.skip_held = 1;
    presentation.context = &context;
    presentation.frame = movie_frame;
    presentation.strip = movie_strip;
    presentation.read_buttons = movie_buttons;
    playback.presentation = &presentation;
    playback.page_stride = 240u;
    playback.skip_after_present = 1;
    playback.preserve_volume = 1;
    volume = r_u8(0x8007BB58u);
    result = movie_run(media, final_frame, &playback, volume);
    free(context.border);
    if (result < 0) {
        if (result == -3) w_u32(0x8007BB84u, 0xFFFFFFFDu);
        return result;
    }
    if (r_u32(0x8007BB94u) != 0u) w_u32(0x8007BB94u, 0u);
    if (r_u32(0x8007BB98u) != 0u) w_u32(0x8007BB98u, 0u);
    return 0;
}


