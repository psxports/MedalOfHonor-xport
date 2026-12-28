#include "sound.h"

#include "psx_spu.h"

#include "audio.h"
#include "diagnostics.h"
#include "game_main.h"
#include "level2p_music.h"
#include "level_music.h"
#include "shell_audio.h"

static uint32 sound_set_vm_transfer_mode(uint32 mode);
static uint32 sound_transfer_not_complete(void);
static void sound_start_sequence_timer(uint32 vblank_counter);
static void initialize_sound_library(void);
static void sound_quit_sequence_driver(void);

uint32 sound_set_mono(void)
{
    FUNCTION_MARKER(0x8001E4BC, "SLUS_009.74");
    SsSetMono();
    return 1;
}

void sound_set_stereo(void)
{
    FUNCTION_MARKER(0x8001E4CC, "SLUS_009.74");
    SsSetStereo();
}

uint16 sound_read_voice_pitch(sint32 voice)
{
    uint32 pitch;
    FUNCTION_MARKER(0x8001D120, "SLUS_009.74");
    if (voice < 0 || voice >= 24)
        XPORT_TODO;
    if (!spu_mmio_read(NULL, 0x1F801C04 + voice * 16, 2, &pitch))
        XPORT_TODO;
    return (uint16)pitch;
}

uint32 sound_set_irq_address(uint32 address)
{
    FUNCTION_MARKER(0x8001DF70, "SLUS_009.74");
    if (address > 0x7FFF8)
        return 0;
    return _spu_FsetRXXa(0xD2, address);
}

PsxInterruptCallback sound_set_transfer_callback(PsxInterruptCallback callback)
{
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x8001DF40, "SLUS_009.74");
    if (callback == spu_level_transfer_callback)
        require_active_level(1);
    else if (callback == spu_level2p_transfer_callback)
        require_active_level(2);
    else if (callback)
        runtime_error("Unsupported SPU transfer callback", 0);
    prev = SpuSetTransferCallback(callback);
    if (prev && prev != spu_level_transfer_callback && prev != spu_level2p_transfer_callback)
    {
        SpuSetTransferCallback(prev);
        runtime_error("Unknown previous SPU transfer callback", 0);
    }
    return prev;
}

PsxInterruptCallback sound_set_irq_callback(PsxInterruptCallback callback)
{
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x8001C698, "SLUS_009.74");
    if (callback == spu_level_irq_callback)
        require_active_level(1);
    else if (callback == spu_level2p_irq_callback)
        require_active_level(2);
    else if (callback)
        runtime_error("Unsupported SPU interrupt callback", 9);
    prev = InterruptCallback(9, callback);
    if (prev && prev != spu_level_irq_callback && prev != spu_level2p_irq_callback)
    {
        InterruptCallback(9, prev);
        runtime_error("Unknown previous SPU interrupt callback", 9);
    }
    return prev;
}

static void reset_sound_device(sint32 mode)
{
    FUNCTION_MARKER(0x80021B80, "SLUS_009.74");
    spu_sequence_vm_initialize_device(mode != 0, spu_sequence_vm_dma);
}

sint32 sound_set_irq_mode(sint32 mode)
{
    uint32 control;
    FUNCTION_MARKER(0x8001DD80, "SLUS_009.74");
    if (mode == 0 || mode == 3)
    {
        if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &control) || !spu_mmio_write(NULL, 0x1F801DAA, 2, control & ~0x40, 3) || !spu_mmio_read(NULL, 0x1F801DAA, 2, &control))
            XPORT_TODO;
        if (control & 0x40)
            return -1;
    }
    if (mode == 1 || mode == 3)
    {
        if (!spu_mmio_read(NULL, 0x1F801DAA, 2, &control) || !spu_mmio_write(NULL, 0x1F801DAA, 2, control | 0x40, 3) || !spu_mmio_read(NULL, 0x1F801DAA, 2, &control))
            XPORT_TODO;
        if (!(control & 0x40))
            return -1;
    }
    return mode;
}

void sound_set_tick_mode(sint32 mode)
{
    FUNCTION_MARKER(0x8001FDB8, "SLUS_009.74");
    SsSetTickMode(mode);
}

void sound_stop_sequence_clock(void)
{
    SpuSequenceClock *clock;
    FUNCTION_MARKER(0x800204C8, "SLUS_009.74");
    clock = spu_sequence_clock();
    if (clock->manual)
        return;
    clock->half_rate = 0;
    if (clock->interrupt == 127)
        return;
    EnterCriticalSectionPSX();
    spu_sequence_stop_timer();
    if (clock->direct_vblank)
        clock->direct_vblank = 0;
    else if (clock->interrupt == 0)
        clock->previous_vblank = 0;
    ExitCriticalSection();
    clock->interrupt = 127;
}

sint16 sound_transfer_shell_bank(const uint8 *body, uint32 readable_bytes, sint16 bank)
{
    FUNCTION_MARKER(0x8001FB68, "SLUS_009.74");

    return spu_vab_trans_body_native(body, readable_bytes, bank);
}

void sound_close_vab(sint16 bank)
{
    SpuVabNativeView view;

    FUNCTION_MARKER(0x80020418, "SLUS_009.74");
    if ((uint16)bank >= 16)
        return;

    vab_check_close_profile(bank);
    if (!spu_vab_native_view(bank, &view))
        return;

    if (spu_vab_close_sticky(bank) == 0xFFFFFFFF)
        XPORT_TODO;
    if (sound_transfer_not_complete() == 1)
        sound_set_vm_transfer_mode(0);
}

uint32 clear_sound_memory(uint32 bytes)
{
    FUNCTION_MARKER(0x80020268, "SLUS_009.74");

    /* the native service rejects repeated address cycling and missing setup */
    if (spu_clear_reverb_native(spu_native_transfer_state->address_units << 3, bytes) != 0)
        runtime_error("Unsupported SPU zero-transfer span or binding", 0x80020268);
    return bytes + 63 & ~63;
}

static uint32 sound_set_vm_transfer_mode(uint32 mode)
{
    FUNCTION_MARKER(0x80029420, "SLUS_009.74");
    return spu_sequence_vm_transfer_mode(mode);
}

void initialize_sound_device(void)
{
    FUNCTION_MARKER(0x800203F8, "SLUS_009.74");
    reset_sound_device(0);
}

void sound_enable_reverb(void)
{
    FUNCTION_MARKER(0x8001FC58, "SLUS_009.74");
    if (SpuSetReverb(1) < 0)
        XPORT_TODO;
}

static uint32 sound_transfer_not_complete(void)
{
    FUNCTION_MARKER(0x80029448, "SLUS_009.74");
    return spu_native_transfer_state->completion != 1;
}

void sound_start_sequence_clock(void)
{
    FUNCTION_MARKER(0x80020138, "SLUS_009.74");
    sound_start_sequence_timer(0);
}

static void sound_start_sequence_timer(uint32 vblank_counter)
{
    FUNCTION_MARKER(0x8001FF08, "SLUS_009.74");
    spu_sequence_start_timer(vblank_counter);
}

void sound_disable_reverb(void)
{
    FUNCTION_MARKER(0x800201F8, "SLUS_009.74");
    SpuSetReverb(0);
}

uint32 sound_init(void)
{
    initialize_sound_library();
    sequence_bind();
    return 0;
}

static void initialize_sound_library(void)
{
    FUNCTION_MARKER(0x8001582C, "SLUS_009.74");
    SsInit();
}

uint32 sound_upload_samples(const void *samples, uint32 bytes)
{
    SpuWrite(samples, bytes);
    if (spu_transfer_failed())
        runtime_error("Unsupported SPU write binding", 0x8001575C);
    if (bytes && spu_native_transfer_state->normalized_mode == 0)
        spu_sequence_vm_dma();
    return bytes;
}

void music_upload_pending(void)
{
    uint8 *samples = level_audio.samples + level_audio.cursor;
    if (!level_audio.block)
    {
        uint32 len = level_audio.remaining;
        uint32 flag = (sint32)len < 0x5000 ? len - 15 : 0x4FF1;
        if (flag >= 0x5000)
            runtime_error("Invalid music loop flag", len);
        samples[flag] = 3;
    }
    sound_upload_samples(samples, 0x5000);
    level_audio.transfer_pending = 0;
}

uint32 sound_transfer_bank_body(const uint8 *src, uint32 bytes)
{
    FUNCTION_MARKER(0x8001575C, "SLUS_009.74");
    if (bytes > 0x7EFF0)
        bytes = 0x7EFF0;
    return sound_upload_samples(src, bytes);
}

void sound_quit_vm(void)
{
    FUNCTION_MARKER(0x8001D160, "SLUS_009.74");
    sound_quit_sequence_driver();
}

void sound_reset_for_level(void)
{
    FUNCTION_MARKER(0x8001AF68, "SLUS_009.74");
    reset_sound_device(1);
}

static void sound_quit_sequence_driver(void)
{
    FUNCTION_MARKER(0x800269C8, "SLUS_009.74");
    spu_sequence_vm_quit();
}

void sound_set_master_volume(uint32 left, uint32 right)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x80015B68, "SLUS_009.74");
    attribute.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    attribute.mvol.left = (sint16)(left & 0x7FFF);
    attribute.mvol.right = (sint16)(right & 0x7FFF);
    SpuSetCommonAttr(&attribute);
}

void sound_set_cd_mix(uint32 enabled)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x8001586C, "SLUS_009.74");
    attribute.mask = SPU_COMMON_CDMIX;
    attribute.cd.mix = enabled != 0;
    SpuSetCommonAttr(&attribute);
}

void sound_set_cd_volume(uint32 left, uint32 right)
{
    SpuCommonAttr attribute = {0};
    FUNCTION_MARKER(0x80015BE8, "SLUS_009.74");
    attribute.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
    attribute.cd.volume.left = (sint16)left;
    attribute.cd.volume.right = (sint16)right;
    SpuSetCommonAttr(&attribute);
}

void sound_voice_volume(uint32 voice, sint16 *left, sint16 *right)
{
    SpuVoiceAttr attrib = {0};
    uint16 volume;
    if (voice >= 24 || !left || !right || !spu_dma_event_state.initialized)
        runtime_error("Invalid native voice volume query", voice);
    attrib.voice = 1u << voice;
    attrib.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    SpuGetVoiceAttr(&attrib);
    volume = attrib.volume.left;
    *left = (sint16)(volume < 0x4000 ? volume : volume - 0x8000u);
    volume = attrib.volume.right;
    *right = (sint16)(volume < 0x4000 ? volume : volume - 0x8000u);
}

static uint32 sdk_sequence_key_off_protected(sint16 sequence)
{
    SpuVmState *state = spu_vm_state();
    if (state->events.voice_count > 24)
        runtime_error("Invalid sequence key-off voice count", state->events.voice_count);
    if (state->events.voice_count && state->protection)
        runtime_error("Unsupported protected sequence key-off profile", state->protection);
    return spu_sequence_vm_sequence_key_off(sequence);
}

static uint32 sequence_flush(void)
{
    SsFlush();
    /* the pump discards this callback's transport result */
    return 0;
}

static uint32 sequence_delta(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_read_delta(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_next(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_next_separation(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_end(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_end_of_track(&spu_sequence_scheduler, sequence, separation, sequence_next, sdk_sequence_key_off_protected);
}

static uint32 sequence_event(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_read_event(&spu_sequence_scheduler, sequence, separation, &spu_sequence_handlers, sequence_delta, sequence_end);
}

static uint32 sequence_play(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_play_tick(&spu_sequence_scheduler, sequence, separation, sequence_event);
}

static uint32 sequence_get_volume(sint16 handle, uint16 *left, uint16 *right)
{
    return spu_sequence_vm_get_sequence_volume(&spu_sequence_scheduler, handle, left, right);
}

static uint32 sequence_set_volume(sint16 handle, sint16 left, sint16 right, sint16 mode)
{
    return spu_sequence_vm_set_sequence_volume(&spu_sequence_scheduler, handle, left, right, mode);
}

static uint32 sequence_ramp(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_crescendo(&spu_sequence_scheduler, sequence, separation, sequence_get_volume, sequence_set_volume);
}

static void sequence_tempo(sint16 sequence, sint16 separation)
{
    spu_sequence_scheduler_tempo_ramp(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_pause(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_pause(&spu_sequence_scheduler, sequence, separation, sdk_sequence_key_off_protected);
}

static void sequence_resume(sint16 sequence, sint16 separation)
{
    spu_sequence_scheduler_resume(&spu_sequence_scheduler, sequence, separation);
}

static uint32 sequence_stop(sint16 sequence, sint16 separation)
{
    return spu_sequence_scheduler_stop(&spu_sequence_scheduler, sequence, separation, sdk_sequence_key_off_protected);
}

void sequence_bind(void)
{
    static const SpuSequencePumpOps operations = {sequence_flush, sequence_play, sequence_ramp, sequence_ramp, sequence_tempo, sequence_pause, sequence_resume, sequence_stop};
    spu_sequence_bind_pump(&operations);
    spu_sequence_clock()->tick = SsSeqCalledTbyT;
}
