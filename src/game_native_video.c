#include "batch.h"
#include "game_shell_signatures.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

static uint8 movie_volume;
static sint32 movie_error;

void native_movie_initialize(void)
{
    CdlATV volume = {127, 127, 127, 127};
    uint8 response[8];
    shell_resources.movie_buffers[0] = NULL;
    shell_resources.movie_buffers[1] = NULL;
    movie_volume = 110;
    movie_error = 0;
    CdControl(CdlDemute, NULL, response);
    CdMix(&volume);
}

void native_render_movie_screen(SCREEN_STATE *screen)
{
    uint32 volume = game_settings.effects_volume << 5;
    if ((volume & 0xFFE0) >= 128) volume = 127;
    MOVIE_SETTINGS settings = {
        .width = 320, .image_width = 320, .image_height = 240,
        .final_frame = 0x7FFFFFFF, .stream_parameter = 0x20400,
        .volume = (uint16)volume, .poll_input = movie_poll_skip, .export_x = 512
    };
    shell_configure_movie(screen, &settings);
    shell_mix_cd_audio(127, game_settings.sound_mode == 1);
    movie_volume = 127;
    if ((sint32)shell_draw_background(screen) < 0)
        draft_fail_fast("Movie screen service failed", 0x800429A0u);
}

static sint32 movie_run(const char *media, uint32 last_frame,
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
    if (!media) return -3;
    while (*media == 0x5Cu || *media == '/') ++media;
    memcpy(path, "DATA/", 5u);
    for (i = 0u; i < sizeof(path) - 5u; ++i) {
        uint8 byte = (uint8)media[i];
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
            (sint16)(game_settings.effects_volume >= 4u ? 0x3FFFu : game_settings.effects_volume * 4096u);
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
    uint32 (*poll_input)(void);
    uint32 *border;
} MovieContext;

static sint32 movie_frame(void *opaque, uint32 number)
{
    MovieContext *context = opaque;
    PSX_RECT source = {512, 0, 320, 240};
    context->number = number;
    context->pending = 1u;
    if (!context->overlay) return 1;
    if (context->mode != 0u || context->width != 320u || context->x != 0u || context->y != 0u ||
        context->image_width != 320u || context->image_height != 240u)
        draft_fail_fast("Unsupported movie border geometry", context->width);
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
    uint32 result;

    if (context->pending == 0u || !xport_fmv_ready()) return 0u;
    context->pending = 0u;
    if (!context->poll_input) return 0u;
    result = context->poll_input();
    return result == 2u ? PADRdown : 0u;
}



sint32 shell_play_movie(const SHELL_MOVIE *movie)
{
    MovieContext context = {0};
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    uint32 final_frame;
    sint32 volume, result;
    const MOVIE_SETTINGS *settings = &movie->settings;
    movie_error = 0;
    context.mode = settings->mode;
    context.width = settings->width;
    context.x = settings->x;
    context.y = settings->y;
    context.image_width = settings->image_width;
    context.image_height = settings->image_height;
    context.overlay = movie->framed;
    context.poll_input = settings->poll_input;
    final_frame = movie->last_frame;
    if (settings->export_frame) draft_fail_fast("Unsupported movie frame export", final_frame);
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
    volume = movie_volume;
    result = movie_run(movie->path, final_frame, &playback, volume);
    free(context.border);
    if (result < 0) {
        if (result == -3) movie_error = -3;
        return result;
    }
    shell_resources.movie_buffers[0] = NULL;
    shell_resources.movie_buffers[1] = NULL;
    return 0;
}


