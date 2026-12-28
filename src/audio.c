#include "audio.h"

#include "psx_spu.h"

#include "sound.h"

LEVEL_AUDIO level_audio;

void sound_capture_paused_voice(uint32 voice)
{
    uint32 raw_left, raw_right;
    if (voice >= 24)
        XPORT_TODO;
    if (!spu_mmio_read(NULL, 0x1F801C00 + voice * 16, 2, &raw_left))
        XPORT_TODO;
    if (!spu_mmio_read(NULL, 0x1F801C02 + voice * 16, 2, &raw_right))
        XPORT_TODO;
    if (raw_left >= 0x4000)
        raw_left -= 0x8000;
    if (raw_right >= 0x4000)
        raw_right -= 0x8000;
    level_audio.paused[voice].left = (sint16)raw_left;
    level_audio.paused[voice].right = (sint16)raw_right;
    level_audio.paused[voice].pitch = sound_read_voice_pitch((sint32)voice);
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    SpuSetVoicePitch((sint32)voice, 0);
}

void spu_voice_adsr(sint32 voice, uint16 attack, uint16 decay, uint16 sustain, uint16 release, uint16 level, sint32 attack_mode, sint32 sustain_mode, sint32 release_mode)
{
    SpuVoiceAttr attrib = {0};
    if (voice < 0 || voice >= 24)
        XPORT_TODO;
    attrib.voice = 1u << voice;
    attrib.mask = SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR | SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL | SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_RMODE;
    attrib.ar = attack & 0x7F;
    attrib.dr = decay & 0xF;
    attrib.sr = sustain & 0x7F;
    attrib.rr = release & 0x1F;
    attrib.sl = level & 0xF;
    attrib.a_mode = attack_mode;
    attrib.s_mode = sustain_mode;
    attrib.r_mode = release_mode;
    spu_mmio_initialize();
    SpuSetVoiceAttr(&attrib);
}
