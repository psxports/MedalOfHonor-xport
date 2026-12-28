#ifndef MOH_SOUND_H
#define MOH_SOUND_H

#include "psx.h"

uint32 sound_set_mono(void);
void sound_set_stereo(void);
uint16 sound_read_voice_pitch(sint32 voice);
uint32 sound_set_irq_address(uint32 address);
PsxInterruptCallback sound_set_transfer_callback(PsxInterruptCallback callback);
PsxInterruptCallback sound_set_irq_callback(PsxInterruptCallback callback);
sint32 sound_set_irq_mode(sint32 mode);
void sound_set_tick_mode(sint32 mode);
void sound_stop_sequence_clock(void);
sint16 sound_transfer_shell_bank(const uint8 *body, uint32 readable_bytes, sint16 bank);
void sound_close_vab(sint16 bank);
uint32 clear_sound_memory(uint32 bytes);
void initialize_sound_device(void);
void sound_enable_reverb(void);
void sound_start_sequence_clock(void);
void sound_disable_reverb(void);
uint32 sound_init(void);
uint32 sound_upload_samples(const void *samples, uint32 bytes);
void music_upload_pending(void);
uint32 sound_transfer_bank_body(const uint8 *src, uint32 bytes);
void sound_quit_vm(void);
void sound_reset_for_level(void);
void sound_set_master_volume(uint32 left, uint32 right);
void sound_set_cd_mix(uint32 enabled);
void sound_set_cd_volume(uint32 left, uint32 right);
void sound_voice_volume(uint32 voice, sint16 *left, sint16 *right);
void sequence_bind(void);

#endif
