#include "batch.h"
#if defined(AP_WEB)
#include "psx_spu.h"
#include <emscripten/emscripten.h>
#include <stdio.h>
#include <string.h>

static struct {
    XportVagStream *stream;
    XportVagInfo info;
    SpuCommonAttr saved;
    char path[80];
    sint16 history[2], samples[28];
    uint32 sample, source_frames, output_frames, nonzero_frames;
    sint32 gain, paused, suspended, error;
} music;

static sint32 music_rewind(void)
{
    xport_vag_close(music.stream);
    music.stream = xport_vag_open(music.path);
    memset(&music.info, 0, sizeof(music.info));
    music.history[0] = music.history[1] = 0;
    music.sample = 56;
    music.source_frames = 0;
    return music.stream != NULL;
}

static uint32 music_pcm(void *context, sint16 *output, uint32 frames)
{
    uint32 count = 0;
    uint8 block[16];
    sint32 ready;

    memset(output, 0, frames * 2u * sizeof(*output));
    if (music.paused || music.suspended || music.error) return frames;
    while (count < frames) {
        ready = xport_vag_info(music.stream, &music.info);
        if (ready == 0) break;
        if (ready < 0 || music.info.channels != 1 || music.info.sample_rate != 22050) goto fail;
        if (music.sample == 56) {
            if (music.source_frames == music.info.frames) {
                if (!music_rewind()) goto fail;
                continue;
            }
            ready = xport_vag_read(music.stream, block, NULL, 1);
            if (ready == 0) break;
            if (ready < 0 || !spu_decode_adpcm_block(block, &music.history[0], &music.history[1], music.samples)) goto fail;
            music.sample = 0;
        }
        /* match the original half-rate voice using two output frames per sample */
        output[count * 2] = output[count * 2 + 1] =
            (sint16)((sint32)music.samples[music.sample / 2] * music.gain / 0x4000);
        if (output[count * 2]) ++music.nonzero_frames;
        if (++music.sample % 2 == 0) ++music.source_frames;
        ++count;
        ++music.output_frames;
    }
    return count;
fail:
    music.error = 1;
    return count;
}

void web_music_stop(void)
{
    if (!music.stream) return;
    spu_set_cd_pcm_source(NULL, NULL);
    xport_vag_close(music.stream);
    SpuSetCommonAttr(&music.saved);
    memset(&music, 0, sizeof(music));
}

void web_music_update(const char *path, uint32 setting, sint32 paused)
{
    static const sint16 volume[7] = {0, 0x800, 0x1000, 0x2000, 0x3000, 0x3800, 0x3FFF};
    SpuCommonAttr current = {0};
    if (!path) { web_music_stop(); return; }
    if (music.error) draft_fail_fast("VAG music stream failed", 0);
    if (strcmp(path, music.path)) {
        web_music_stop();
        if (strlen(path) >= sizeof(music.path)) draft_fail_fast("Music path too long", 0);
        strcpy(music.path, path);
        if (!music_rewind()) draft_fail_fast("Cannot open VAG music", 0);
        SpuGetCommonAttr(&music.saved);
        music.saved.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    }
    music.gain = setting < 7 ? volume[setting] : 0;
    music.paused = paused;
    if (!music.suspended) {
        current.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
        current.cd.mix = 1;
        current.cd.volume.left = current.cd.volume.right = 0x3FFF;
        SpuSetCommonAttr(&current);
        spu_set_cd_pcm_source(music_pcm, NULL);
    }
}

void web_music_suspend(sint32 suspended)
{
    music.suspended = suspended;
    if (!music.stream) return;
    spu_set_cd_pcm_source(suspended ? NULL : music_pcm, NULL);
}

EMSCRIPTEN_KEEPALIVE uint32 web_music_frames(void) { return music.output_frames; }
EMSCRIPTEN_KEEPALIVE uint32 web_music_nonzero_frames(void) { return music.nonzero_frames; }
EMSCRIPTEN_KEEPALIVE uint32 web_music_error(void) { return (uint32)music.error; }
#endif
