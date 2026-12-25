#include "batch.h"
#include "psx.h"
#include <string.h>



void level_queue_voice_stop(uint32 voice, uint32 *mask)
{
    LEVEL_VOICE *record;
    FUNCTION_MARKER(0x80042664, "LEVEL.BIN");
    if (!voice) return;
    if (voice >= 24) draft_fail_fast("Invalid sound voice", voice);
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    record = &level_audio.voices[voice];
    *mask |= 1u << (voice & 31);
    level_audio.key_status[voice] = 0;
    record->fade_remaining = (uint8)0;
    record->repeat = (uint8)0;
    record->owner = 0;
    record->fade_length = (uint8)0xFF;
}
