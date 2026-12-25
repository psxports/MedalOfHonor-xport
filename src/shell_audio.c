#include "game_shell_signatures.h"
#include "batch.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdlib.h>
#include <string.h>

SHELL_AUDIO shell_audio;

void shell_mix_cd(uint8 volume)
{
    CdlATV attr;
    FUNCTION_MARKER(0x80063834, "SHELL.BIN");
    switch (shell_audio.cd_gain) {
    case 0: volume = 0; break;
    case 1: volume -= 16; break;
    case 3: volume += 16; break;
    default: break;
    }
    memset(&attr, 0, sizeof(attr));
    attr.val0 = volume; attr.val1 = volume; attr.val2 = volume; attr.val3 = volume;
    CdMix(&attr);
}

void shell_init_audio(void)
{
    uint32 index, delay;
    FUNCTION_MARKER(0x800631D0, "SHELL.BIN");
    memset(shell_audio.slots, 0, sizeof(shell_audio.slots));
    delay = shell_session.first_entry ? 16 : 1;
    VSync(delay);
    sub_800203F8();
    SpuSetTransferStartAddr(0x66FFFu);
    draft_missing_call(0x80020268, (uint32)0x19000);
    /* todo: reconcile the original1582C SDK initializer during final integration */
    native_sound_init();
    sound_set_tick_mode(1);
    SsSetMVol(127, 127);
    sound_start_sequence_clock();
    sound_disable_reverb();
    draft_missing_call(0x8001FC78, (uint32)0);
    draft_missing_call(0x8001F70C, (uint32)0, (uint32)0);
    draft_missing_call(0x80020968, (uint32)0, (uint32)0, (uint32)1);
    draft_missing_call(0x8001E2EC, (uint32)0, (uint32)127, (uint32)127);
    draft_missing_call(0x8001FC78, (uint32)3);
    sound_enable_reverb();
    draft_missing_call(0x8001F70C, (uint32)40, (uint32)40);
    shell_mix_cd(64);
    shell_reset_vab_slots();
    if (shell_audio.init_stereo)
        sound_set_stereo();
    else
        sound_set_mono();
    for (index = 0; index < 16; ++index) {
        shell_audio.slots[15 - index].loaded = 0;
    }
}

void shell_apply_audio(void)
{
    uint32 index, mode, volume, serial, flag;
    sint32 voice_volume;
    FUNCTION_MARKER(0x8004DC40, "SHELL.BIN");
    mode = game_settings.sound_mode;
    shell_audio.mute = 0;
    shell_audio.stereo = mode == 0;
    mode = game_settings.sound_mode;
    if (mode == 2)
    {
        shell_audio.stereo = 1;
        shell_audio.mute = 1;
    }
    volume = game_settings.effects_volume;
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    volume *= 21;
    if (bank) {
        bank->right = volume;
        bank->left = volume;
    }
    serial = shell_audio.serial_volume;
    shell_audio.effect_volume = volume & 255;
    SsSetMVol((sint16)serial, (sint16)serial);
    for (index = 0; index < 24; ++index)
    {
        flag = shell_audio.muted[index];
        if (flag)
            shell_mute_voice(index);
        else
        {
            voice_volume = (sint16)shell_audio.effect_volume;
            draft_missing_call(0x8001E42C, index,
                (uint32)voice_volume, (uint32)voice_volume);
        }
    }
    if (shell_audio.stereo)
        sound_set_stereo();
    else
        sound_set_mono();
    flag = shell_audio.mute;
    spu_native_set_mute(flag != 0);
}

uint32 shell_pick_voice(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8006349C, "SHELL.BIN");
    SpuGetAllKeysStatus(shell_audio.key_status);
    for (voice = 12; voice < 24; ++voice) {
        if (shell_audio.key_status[voice] != 1) {
            SpuSetKey(0, 1 << voice);
            return voice;
        }
    }
    return -1;
}

void shell_start_sample(uint32 bank, sint32 sample, uint32 voice, uint32 left,
    uint32 right, uint32 rate, uint32 variation)
{
    SpuVoiceAttr attr = {0};
    uint32 offset = 0, index, product;
    sint32 spread;
    uint8 setting;
    FUNCTION_MARKER(0x80063510, "SHELL.BIN");
    attr.mask = 0xFF93;
    attr.voice = 1u << (voice & 31);
    attr.volume.left = left << 7;
    setting = shell_audio.effect_gain;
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
    if (bank >= 16 || (uint32)sample >= 256) abort();
    const SHELL_VAB *vab = &shell_audio.slots[bank];
    product = (sint16)vab->pitch[sample] * rate;
    attr.pitch = (sint32)product >> 16;
    product = attr.pitch * variation;
    spread = (sint32)product >> 15;
    if (spread) {
        sint32 random_value = (sint32)random_next();
        product = attr.pitch * variation;
        spread = (sint32)product >> 15;
        /* original BREAK7/BREAK6 remain fail-fast, without host division overflow */
        if (!spread || (spread == -1 && random_value == (-2147483647 - 1))) abort();
        attr.pitch = attr.pitch + ((sint32)product >> 16) - random_value % spread;
    }
    for (index = 0; index <= (uint32)sample; ++index) {
        offset += vab->sample_units[index] * 8;
    }
    attr.addr = vab->spu_addr + offset;
    attr.a_mode = 5; attr.r_mode = 3; attr.s_mode = 1;
    attr.ar = 0; attr.dr = 15; attr.sr = 127; attr.rr = 0; attr.sl = 15;
    SpuSetVoiceAttr(&attr);
    SpuSetKey(1, attr.voice);
    SpuGetVoiceAttr(&attr);
    /* voice exhaustion writes the slot flag preceding the key array */
    if (voice == (uint32)-1) shell_audio.available[15] = 1;
    else shell_audio.key_status[voice] = 1;
}

void shell_play_sample(sint32 sample)
{
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    if (!bank) {
        shell_audio.error = -2;
        return;
    }
    if ((uint32)sample >= bank->count) abort();
    uint32 voice = shell_pick_voice();
    shell_audio.last_voice = voice;
    bank->voices[sample] = voice;
    shell_start_sample(bank->slot, sample, voice, bank->left, bank->right, bank->rate, bank->variation);
}

void shell_play_anim_sound(sint32 sample)
{
    FUNCTION_MARKER(0x8004E290, "SHELL.BIN");
    if (sample < 0) return;
    uint32 volume = game_settings.effects_volume * 21;
    if (volume & 0x80) volume = 127;
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    if (!bank) { shell_audio.error = -2; return; }
    uint8 saved_left = bank->left, saved_right = bank->right;
    bank->right = volume;
    bank->left = volume;
    shell_play_sample(sample);
    bank->left = saved_left;
    bank->right = saved_right;
}

void shell_mute_voice(uint32 voice)
{
    sint32 sdk_voice;
    FUNCTION_MARKER(0x8004E39C, "SHELL.BIN");
    sdk_voice = (sint16)voice;
    shell_audio.muted[voice] = 1;
    draft_missing_call(0x8001E42C, (uint32)sdk_voice, (uint32)0, (uint32)0);
}

void shell_shutdown_audio(void)
{
    FUNCTION_MARKER(0x80063124u, "SHELL.BIN");
    sound_disable_reverb();
    draft_missing_call(0x8001FC78u, 0u);
    draft_missing_call(0x8001F70Cu, 0u, 0u);
    SpuSetTransferStartAddr(0x66FFFu);
    draft_missing_call(0x80020268u, 0x19000u);
    VSync(10);
    sound_stop_sequence_clock();
    sound_quit_vm();
}
