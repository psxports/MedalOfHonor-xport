#include "game_shell_signatures.h"
#include "batch.h"
#include "psx.h"
#include "psx_spu.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void shell_reset_vab_slots(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800637FC, "SHELL.BIN");
    for (index = 0; index < 16; ++index) {
        shell_audio.slots[index].loaded = 0;
        shell_audio.slots[index].bank = -1;
    }
}

uint16 vab_sample_pitch(uint32 sample, uint32 programs, const uint8 *header, const uint8 *keys)
{
    static const uint16 note_pitch[128] = {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xF1A1, 0xE411, 0xD744,
        0xCB2F, 0xBFC8, 0xB504, 0xAADC, 0xA145, 0x9837, 0x8FAC, 0x879C,
        0x8000, 0x78D0, 0x7208, 0x6BA2, 0x6597, 0x5FE4, 0x5A82, 0x556E,
        0x50A2, 0x4C1B, 0x47D6, 0x43CE, 0x4000, 0x3C68, 0x3904, 0x35D1,
        0x32CB, 0x2FF2, 0x2D41, 0x2AB7, 0x2851, 0x260D, 0x23EB, 0x21E7,
        0x2000, 0x1E34, 0x1C82, 0x1AE8, 0x1965, 0x17F9, 0x16A0, 0x155B,
        0x1428, 0x1306, 0x11F5, 0x10F3, 0x1000, 0x0F1A, 0x0E41, 0x0D74,
        0x0CB2, 0x0BFC, 0x0B50, 0x0AAD, 0x0A14, 0x0983, 0x08FA, 0x0879,
        0x0800, 0x078D, 0x0720, 0x06BA, 0x0659, 0x05FE, 0x05A8, 0x0556,
        0x050A, 0x04C1, 0x047D, 0x043C, 0x0400, 0x03C6, 0x0390, 0x035D,
        0x032C, 0x02FF, 0x02D4, 0x02AB, 0x0285, 0x0260, 0x023E, 0x021E,
        0x0200, 0x01E3, 0x01C8, 0x01AE, 0x0196, 0x017F, 0x016A, 0x0155,
        0x0142, 0x0130, 0x011F, 0x010F, 0x0100, 0x00F1, 0x00E4, 0x00D7,
        0x00CB, 0x00BF, 0x00B5, 0x00AA, 0x00A1, 0x0098, 0x008F, 0x0087,
        0x0080, 0x0078, 0x0072, 0x006B, 0x0000, 0x0000, 0x0000, 0x0000
    };
    for (uint32 index = 0; index < programs * 16; ++index) {
        const uint8 *tone = header + 0x824 + index * 32;
        uint32 tone_sample = tone[0x13] * 256u + tone[0x12];
        if (sample == tone_sample - 1) {
            if (tone[0] >= 128) abort();
            uint16 pitch;
            if (keys && tone[0] >= 124) {
                uint32 offset = (tone[0] - 124u) * 2u;
                pitch = (uint16)(keys[offset] | (keys[offset + 1] << 8));
            } else {
                pitch = note_pitch[tone[0]];
            }
            return pitch < 0x1000 ? pitch : 0x1000;
        }
    }
    return 0x800;
}

uint16 shell_sample_pitch(uint32 sample, uint32 programs, const uint8 *header)
{
    FUNCTION_MARKER(0x8006377C, "SHELL.BIN");
    return vab_sample_pitch(sample, programs, header, NULL);
}

sint32 shell_transfer_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry)
{
    sint32 signed_slot = (sint16)slot;
    uint32 bytes, declared, magic;
    uint16 programs;
    sint16 bank, transferred;
    SpuVabNativeView view;
    FUNCTION_MARKER(0x80063314, "SHELL.BIN");
    if ((uint32)signed_slot >= 16 || !entry || entry->size < 24) return -2;
    SHELL_VAB *vab = &shell_audio.slots[signed_slot];
    const uint8 *src = entry->data;
    memcpy(&programs, src + 0x12, sizeof(programs));
    bytes = programs * 512u + 0xA20;
    if (bytes > entry->size) return -1;
    const uint8 *header = vab->header;
    if (vab->loaded) goto release_resource;
    memcpy(vab->header, src, bytes);
    memcpy(&magic, header, sizeof(magic));
    if (magic != 0x56414270) goto release_resource;
    bank = spu_vab_open_head_allocated(header, bytes, -1);
    vab->bank = bank;
    if (bank < 0) return bank;
    if (!spu_vab_native_view(bank, &view)) return -1;
    memcpy(&declared, src + 12, sizeof(declared));
    if (declared > entry->size || declared < bytes || view.body_bytes > declared - bytes) return -1;
    transferred = sub_8001FB68(src + bytes, view.body_bytes, bank);
    if (transferred != vab->bank) return -1;
    SsVabTransCompleted(1);
    memcpy(vab->sample_units, vab->header + bytes - 512, sizeof(vab->sample_units));
    vab->spu_addr = (uint32)spu_native_vab_address(vab->bank);
    for (uint32 index = 0; index < 256; ++index) {
        memcpy(&programs, header + 0x12, sizeof(programs));
        vab->pitch[index] = shell_sample_pitch(index, programs, vab->header);
    }
    vab->loaded = 1;
    return bank;
release_resource:
    /* the borrowed VAB fails the original heap header check */
    {
        sint32 interrupts_enabled = xport_bios_enter_critical();
        if (interrupts_enabled) xport_bios_exit_critical();
#ifdef _DEBUG
        fputs("WARNING - Attempt to free an invalid or corrupt memory block !\n", stdout);
        fflush(stdout);
#endif
    }
    return -1;
}

sint32 shell_open_vab(uint32 slot, const SHELL_ARCHIVE_ENTRY *entry)
{
    sint32 signed_slot = (sint16)slot;
    uint16 programs;
    FUNCTION_MARKER(0x800638D4, "SHELL.BIN");
    if (!entry || entry->size < 24 || (uint32)signed_slot >= 16) return -2;
    memcpy(&programs, entry->data + 0x12, sizeof(programs));
    uint32 bytes = programs * 512u + 0xA20;
    if (bytes > entry->size) return -4;
    uint8 *header = malloc(bytes);
    if (!header) return -4;
    shell_audio.slots[signed_slot].header = header;
    return (sint16)shell_transfer_vab((uint32)signed_slot, entry);
}

SHELL_SOUND_BANK *shell_create_sound_bank(const SHELL_ARCHIVE_ENTRY *entry)
{
    uint16 count;
    FUNCTION_MARKER(0x80062F70, "SHELL.BIN");
    if (!entry || entry->size < 24) return NULL;
    memcpy(&count, entry->data + 0x16, sizeof(count));
    SHELL_SOUND_BANK *bank = calloc(1, sizeof(*bank));
    if (!bank) { shell_audio.error = -4; return NULL; }
    if (count > sizeof(bank->voices) / sizeof(bank->voices[0])) abort();
    bank->count = count;
    uint32 slot = 0;
    while (slot < 16 && !shell_audio.available[slot]) {
        ++slot;
    }
    if (slot < 16) {
        bank->slot = (sint16)slot;
        bank->left = 110;
        bank->right = 110;
        bank->rate = 0x10000;
        bank->variation = 0;
        if (shell_open_vab(bank->slot, entry) >= 0) return bank;
        shell_audio.error = -6;
    } else shell_audio.error = -5;
    free(bank);
    return NULL;
}

SHELL_SOUND_BANK *shell_load_sound_bank(const SHELL_ARCHIVE_ENTRY *entry)
{
    FUNCTION_MARKER(0x80062F50, "SHELL.BIN");
    return shell_create_sound_bank(entry);
}

uint32 shell_close_sound_bank(void)
{
    SHELL_SOUND_BANK *bank = shell_audio.bank;
    sint32 identifier;
    FUNCTION_MARKER(0x80063070, "SHELL.BIN");
    if (!bank) return -2;
    identifier = bank->slot;
    if ((uint16)identifier >= 16) abort();
    shell_audio.available[identifier] = 1;
    identifier = bank->slot;
    sound_close_vab((sint16)identifier);
    free(bank);
    shell_audio.bank = NULL;
    return 0;
}

void shell_free_vab_headers(void)
{
    FUNCTION_MARKER(0x800630CC, "SHELL.BIN");
    for (uint32 slot = 0; slot < 16; ++slot) {
        free(shell_audio.slots[slot].header);
        shell_audio.slots[slot].header = NULL;
    }
}
