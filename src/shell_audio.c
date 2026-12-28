#include "shell_audio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_spu.h"

#include "diagnostics.h"
#include "game_main.h"
#include "shell_archive.h"
#include "shell_progress.h"
#include "shell_session.h"
#include "sound.h"

static void shell_mute_voice(uint32 voice);

SHELL_AUDIO shell_audio;

void shell_mix_cd_audio(uint8 volume, uint8 crossmix)
{
    CdlATV attr;
    FUNCTION_MARKER(0x80063188, "SHELL.BIN");
    if (crossmix)
    {
        attr.val3 = volume;
        attr.val2 = volume;
        attr.val1 = volume;
    }
    else
    {
        attr.val3 = 0;
        attr.val1 = 0;
        attr.val2 = volume;
    }
    attr.val0 = volume;
    CdMix(&attr);
}

static void shell_mix_cd(uint8 volume)
{
    CdlATV attr;
    FUNCTION_MARKER(0x80063834, "SHELL.BIN");
    switch (shell_audio.cd_gain)
    {
        case 0:
            volume = 0;
            break;
        case 1:
            volume -= 16;
            break;
        case 3:
            volume += 16;
            break;
        default:
            break;
    }
    memset(&attr, 0, sizeof(attr));
    attr.val0 = volume;
    attr.val1 = volume;
    attr.val2 = volume;
    attr.val3 = volume;
    CdMix(&attr);
}

void shell_init_audio(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x800631D0, "SHELL.BIN");
    memset(shell_audio.slots, 0, sizeof(shell_audio.slots));
    VSync((shell_session.first_entry ? 16 : 1));
    initialize_sound_device();
    SpuSetTransferStartAddr(0x66FFF);
    clear_sound_memory(0x19000);
    sound_init();
    sound_set_tick_mode(1);
    SsSetMVol(127, 127);
    sound_start_sequence_clock();
    sound_disable_reverb();
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 127, 127);
    SsUtSetReverbType(3);
    sound_enable_reverb();
    SsUtSetReverbDepth(40, 40);
    shell_mix_cd(64);
    shell_reset_vab_slots();
    if (shell_audio.init_stereo)
        sound_set_stereo();
    else
        sound_set_mono();
    for (idx = 0; idx < 16; ++idx)
    {
        shell_audio.slots[15 - idx].loaded = 0;
    }
}

void shell_apply_audio(void)
{
    uint32 idx, mode, volume, serial;
    FUNCTION_MARKER(0x8004DC40, "SHELL.BIN");
    mode = game_settings.sound_mode;
    shell_audio.mute = 0;
    shell_audio.stereo = mode == 0;
    if (game_settings.sound_mode == 2)
    {
        shell_audio.stereo = 1;
        shell_audio.mute = 1;
    }
    volume = game_settings.effects_volume;
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    volume *= 21;
    if (bank)
    {
        bank->right = volume;
        bank->left = volume;
    }
    serial = shell_audio.serial_volume;
    shell_audio.effect_volume = volume & 255;
    SsSetMVol((sint16)serial, (sint16)serial);
    for (idx = 0; idx < 24; ++idx)
    {
        if (shell_audio.muted[idx])
            shell_mute_voice(idx);
        else
        {
            shell_set_voice_volume(idx, (sint32)((sint16)shell_audio.effect_volume));
        }
    }
    if (shell_audio.stereo)
        sound_set_stereo();
    else
        sound_set_mono();
    spu_native_set_mute((uint32)shell_audio.mute != 0);
}

static uint32 shell_pick_voice(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8006349C, "SHELL.BIN");
    SpuGetAllKeysStatus(shell_audio.key_status);
    for (voice = 12; voice < 24; ++voice)
    {
        if (shell_audio.key_status[voice] != 1)
        {
            SpuSetKey(0, 1 << voice);
            return voice;
        }
    }
    return -1;
}

static void shell_start_sample(uint32 bank, sint32 sample, uint32 voice, uint32 left, uint32 right, uint32 rate, uint32 variation)
{
    SpuVoiceAttr attr = {0};
    uint32 offset = 0, idx, product;
    sint32 spread;
    uint8 setting;
    FUNCTION_MARKER(0x80063510, "SHELL.BIN");
    attr.mask = 0xFF93;
    attr.voice = 1u << (voice & 31);
    attr.volume.left = left << 7;
    setting = shell_audio.effect_gain;
    attr.volume.right = right << 7;
    if (setting == 1)
    {
        attr.volume.left = (sint32)(left << 23) >> 17;
        attr.volume.right = (sint32)(right << 23) >> 17;
    }
    else if (setting == 0)
    {
        attr.volume.left = 0;
        attr.volume.right = 0;
    }
    else if (setting == 3)
    {
        attr.volume.left = left << 8;
        attr.volume.right = right << 8;
    }
    if (attr.volume.left > 0x3F7F)
        attr.volume.left = 0x3F7F;
    if (attr.volume.right > 0x3F7F)
        attr.volume.right = 0x3F7F;
    if (bank >= 16 || (uint32)sample >= 256)
        abort();
    const SHELL_VAB *vab = &shell_audio.slots[bank];
    attr.pitch = (sint32)((sint16)vab->pitch[sample] * rate) >> 16;
    if ((sint32)(attr.pitch * variation) >> 15)
    {
        sint32 random_val = random_next();
        product = attr.pitch * variation;
        spread = (sint32)product >> 15;
        /* original BREAK7/BREAK6 remain fail-fast, without host division overflow */
        if (!spread || spread == -1 && random_val == -2147483647 - 1)
            abort();
        attr.pitch = attr.pitch + ((sint32)product >> 16) - random_val % spread;
    }
    for (idx = 0; idx <= (uint32)sample; ++idx)
    {
        offset += vab->sample_units[idx] * 8;
    }
    attr.addr = vab->spu_addr + offset;
    attr.a_mode = 5;
    attr.r_mode = 3;
    attr.s_mode = 1;
    attr.ar = 0;
    attr.dr = 15;
    attr.sr = 127;
    attr.rr = 0;
    attr.sl = 15;
    SpuSetVoiceAttr(&attr);
    SpuSetKey(1, attr.voice);
    SpuGetVoiceAttr(&attr);
    /* voice exhaustion writes the slot flag preceding the key array */
    if (voice == (uint32)-1)
        shell_audio.available[15] = 1;
    else
        shell_audio.key_status[voice] = 1;
}

void shell_play_sample(sint32 sample)
{
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    if (!bank)
    {
        shell_audio.error = -2;
        return;
    }
    if ((uint32)sample >= bank->count)
        abort();
    uint32 voice = shell_pick_voice();
    shell_audio.last_voice = voice;
    bank->voices[sample] = voice;
    shell_start_sample(bank->slot, sample, voice, bank->left, bank->right, bank->rate, bank->variation);
}

void shell_play_anim_sound(sint32 sample)
{
    FUNCTION_MARKER(0x8004E290, "SHELL.BIN");
    if (sample < 0)
        return;
    uint32 volume = game_settings.effects_volume * 21;
    if (volume & 0x80)
        volume = 127;
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    if (!bank)
    {
        shell_audio.error = -2;
        return;
    }
    uint8 saved_left = bank->left, saved_right = bank->right;
    bank->right = volume;
    bank->left = volume;
    shell_play_sample(sample);
    bank->left = saved_left;
    bank->right = saved_right;
}

void shell_set_voice_volume(uint32 voice, sint16 volume)
{
    sint16 gain = (sint16)(volume * 129);
    SsUtSetDetVVol((uint16)voice, gain, gain);
}

static void shell_mute_voice(uint32 voice)
{
    FUNCTION_MARKER(0x8004E39C, "SHELL.BIN");
    shell_audio.muted[voice] = 1;
    shell_set_voice_volume(voice, 0);
}

void shell_shutdown_audio(void)
{
    FUNCTION_MARKER(0x80063124, "SHELL.BIN");
    sound_disable_reverb();
    SsUtSetReverbType(0);
    SsUtSetReverbDepth(0, 0);
    SpuSetTransferStartAddr(0x66FFF);
    clear_sound_memory(0x19000);
    VSync(10);
    sound_stop_sequence_clock();
    sound_quit_vm();
}

void vab_check_close_profile(sint16 bank)
{
    if ((uint16)bank >= 16)
        runtime_error("Invalid native VAB bank", (uint32)(sint32)bank);
}

void shell_reset_vab_slots(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x800637FC, "SHELL.BIN");
    for (idx = 0; idx < 16; ++idx)
    {
        shell_audio.slots[idx].loaded = 0;
        shell_audio.slots[idx].bank = -1;
    }
}

uint16 vab_sample_pitch(uint32 sample, uint32 programs, const uint8 *header, const uint8 *keys)
{
    static const uint16 note_pitch[128] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xF1A1, 0xE411, 0xD744, 0xCB2F, 0xBFC8, 0xB504, 0xAADC, 0xA145, 0x9837, 0x8FAC, 0x879C, 0x8000, 0x78D0, 0x7208, 0x6BA2, 0x6597, 0x5FE4, 0x5A82, 0x556E, 0x50A2, 0x4C1B, 0x47D6, 0x43CE, 0x4000, 0x3C68, 0x3904, 0x35D1, 0x32CB, 0x2FF2, 0x2D41, 0x2AB7, 0x2851, 0x260D, 0x23EB, 0x21E7, 0x2000, 0x1E34, 0x1C82, 0x1AE8, 0x1965, 0x17F9, 0x16A0, 0x155B, 0x1428, 0x1306, 0x11F5, 0x10F3, 0x1000, 0x0F1A, 0x0E41, 0x0D74,
                                           0x0CB2, 0x0BFC, 0x0B50, 0x0AAD, 0x0A14, 0x0983, 0x08FA, 0x0879, 0x0800, 0x078D, 0x0720, 0x06BA, 0x0659, 0x05FE, 0x05A8, 0x0556, 0x050A, 0x04C1, 0x047D, 0x043C, 0x0400, 0x03C6, 0x0390, 0x035D, 0x032C, 0x02FF, 0x02D4, 0x02AB, 0x0285, 0x0260, 0x023E, 0x021E, 0x0200, 0x01E3, 0x01C8, 0x01AE, 0x0196, 0x017F, 0x016A, 0x0155, 0x0142, 0x0130, 0x011F, 0x010F, 0x0100, 0x00F1, 0x00E4, 0x00D7, 0x00CB, 0x00BF, 0x00B5, 0x00AA, 0x00A1, 0x0098, 0x008F, 0x0087, 0x0080, 0x0078, 0x0072, 0x006B, 0x0000, 0x0000, 0x0000, 0x0000};
    for (uint32 idx = 0; idx < programs * 16; ++idx)
    {
        const uint8 *tone = header + 0x824 + idx * 32;
        if (sample == tone[0x13] * 256u + tone[0x12] - 1)
        {
            if (tone[0] >= 128)
                abort();
            uint16 pitch;
            if (keys && tone[0] >= 124)
            {
                uint32 offset = (tone[0] - 124) * 2;
                pitch = (uint16)(keys[offset] | keys[offset + 1] << 8);
            }
            else
            {
                pitch = note_pitch[tone[0]];
            }
            return pitch < 0x1000 ? pitch : 0x1000;
        }
    }
    return 0x800;
}

static uint16 shell_sample_pitch(uint32 sample, uint32 programs, const uint8 *header)
{
    FUNCTION_MARKER(0x8006377C, "SHELL.BIN");
    return vab_sample_pitch(sample, programs, header, NULL);
}

static sint32 shell_transfer_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry)
{
    sint32 signed_slot = (sint16)slot;
    uint32 bytes, declared, magic;
    uint16 programs;
    sint16 bank, transferred;
    SpuVabNativeView view;
    FUNCTION_MARKER(0x80063314, "SHELL.BIN");
    if ((uint32)signed_slot >= 16 || !entry || entry->size < 24)
        return -2;
    SHELL_VAB *vab = &shell_audio.slots[signed_slot];
    const uint8 *src = entry->data;
    memcpy(&programs, src + 0x12, sizeof(programs));
    bytes = programs * 512 + 0xA20;
    if (bytes > entry->size)
        return -1;
    const uint8 *header = vab->header;
    if (vab->loaded)
        goto release_res;
    memcpy(vab->header, src, bytes);
    memcpy(&magic, header, sizeof(magic));
    if (magic != 0x56414270)
        goto release_res;
    bank = spu_vab_open_head_allocated(header, bytes, -1);
    vab->bank = bank;
    if (bank < 0)
        return bank;
    if (!spu_vab_native_view(bank, &view))
        return -1;
    memcpy(&declared, src + 12, sizeof(declared));
    if (declared > entry->size || declared < bytes || view.body_bytes > declared - bytes)
        return -1;
    transferred = sound_transfer_shell_bank(src + bytes, view.body_bytes, bank);
    if (transferred != vab->bank)
        return -1;
    SsVabTransCompleted(1);
    memcpy(vab->sample_units, vab->header + bytes - 512, sizeof(vab->sample_units));
    vab->spu_addr = spu_native_vab_address(vab->bank);
    for (uint32 idx = 0; idx < 256; ++idx)
    {
        memcpy(&programs, header + 0x12, sizeof(programs));
        vab->pitch[idx] = shell_sample_pitch(idx, programs, vab->header);
    }
    vab->loaded = 1;
    return bank;
release_res:
    /* the borrowed VAB fails the original heap header check */
    {
        if (xport_bios_enter_critical())
            xport_bios_exit_critical();
#ifdef _DEBUG
        fputs("WARNING - Attempt to free an invalid or corrupt memory block !\n", stdout);
        fflush(stdout);
#endif
    }
    return -1;
}

static sint32 shell_open_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry)
{
    sint32 signed_slot = (sint16)slot;
    uint16 programs;
    FUNCTION_MARKER(0x800638D4, "SHELL.BIN");
    if (!entry || entry->size < 24 || (uint32)signed_slot >= 16)
        return -2;
    memcpy(&programs, entry->data + 0x12, sizeof(programs));
    uint32 bytes = programs * 512 + 0xA20;
    if (bytes > entry->size)
        return -4;
    uint8 *header = malloc(bytes);
    if (!header)
        return -4;
    shell_audio.slots[signed_slot].header = header;
    return (sint16)shell_transfer_vab(signed_slot, entry);
}

static SHELL_SOUND_BANK *shell_create_sound_bank(const SHELL_ARCHIVE_ENTRY *entry)
{
    uint16 count;
    FUNCTION_MARKER(0x80062F70, "SHELL.BIN");
    if (!entry || entry->size < 24)
        return NULL;
    memcpy(&count, entry->data + 0x16, sizeof(count));
    SHELL_SOUND_BANK *bank = calloc(1, sizeof(*bank));
    if (!bank)
    {
        shell_audio.error = -4;
        return NULL;
    }
    if (count > sizeof(bank->voices) / sizeof(bank->voices[0]))
        abort();
    bank->count = count;
    uint32 slot = 0;
    while (slot < 16 && !shell_audio.available[slot])
    {
        ++slot;
    }
    if (slot < 16)
    {
        bank->slot = (sint16)slot;
        bank->left = 110;
        bank->right = 110;
        bank->rate = 0x10000;
        bank->variation = 0;
        if (shell_open_vab(bank->slot, entry) >= 0)
            return bank;
        shell_audio.error = -6;
    }
    else
        shell_audio.error = -5;
    free(bank);
    return NULL;
}

SHELL_SOUND_BANK *shell_load_sound_bank(const SHELL_ARCHIVE_ENTRY *entry)
{
    FUNCTION_MARKER(0x80062F50, "SHELL.BIN");
    return shell_create_sound_bank(entry);
}

sint32 shell_close_sound_bank(void)
{
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    sint32 identifier;
    FUNCTION_MARKER(0x80063070, "SHELL.BIN");
    if (!bank)
        return -2;
    identifier = bank->slot;
    if ((uint16)identifier >= 16)
        abort();
    shell_audio.available[identifier] = 1;
    sound_close_vab(bank->slot);
    free(bank);
    shell_audio.bank = NULL;
    return 0;
}

void shell_free_vab_headers(void)
{
    FUNCTION_MARKER(0x800630CC, "SHELL.BIN");
    for (uint32 slot = 0; slot < 16; ++slot)
    {
        free(shell_audio.slots[slot].header);
        shell_audio.slots[slot].header = NULL;
    }
}
