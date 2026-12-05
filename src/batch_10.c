#include "batch.h"
#include "psx.h"
#include <string.h>

void sound_stop_mask_refs_native(uint32 voice, XportMemoryRef mask)
{
    uint32 record, value;
    if (!voice) return;
    SpuSetVoiceVolume((sint32)voice, 0, 0);
    record = 0x8009115C + voice * 52;
    if (mask.kind == XPORT_MEMORY_REF_GUEST) value = r_u32(mask.guest_address);
    else memcpy(&value, mask.host_pointer, sizeof(value));
    value |= 1u << (voice & 31);
    if (mask.kind == XPORT_MEMORY_REF_GUEST) w_u32(mask.guest_address, value);
    else memcpy(mask.host_pointer, &value, sizeof(value));
    w_u8(0x800910D0 + voice, 0);
    w_u8(record + 0x12, 0);
    w_u8(record + 0x0E, 0);
    level_sub_8006D84C(record + 4, 0);
    w_u8(record + 0x11, 0xFF);
}

void sub_80042664(uint32 voice, uint32 mask)
{
    FUNCTION_MARKER(0x80042664, "LEVEL.BIN");
    sound_stop_mask_refs_native(voice, xport_guest_ref(mask));
}
