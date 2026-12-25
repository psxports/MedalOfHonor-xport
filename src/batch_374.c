#include "batch.h"

uint32 level_object_contact_native(uint32 callback, uint32 owner, uint32 shape, uint32 other, uint32 other_shape)
{
    switch (callback) {
    case 0x80043E38: return sub_80043E38(owner, shape, other, other_shape);
    case 0x80044014: return sub_80044014(owner, shape, other, other_shape);
    case 0x8004C1B4: return sub_8004C1B4(owner, (sint32)shape, other, (sint32)other_shape);
    case 0x80054C24: return sub_80054C24(owner, shape, other, other_shape);
    case 0x80055864: return level_handle_part_hit(owner, shape, other, other_shape);
    case 0x8007C1D0: return level_sub_8007C1D0(owner, shape, other, other_shape);
    default:
        draft_fail_fast("Unbound LEVEL object callback", callback);
        return 0;
    }
}

uint32 level_object_events_native(uint32 callback, uint32 owner, uint32 events)
{
    switch (callback) {
    case 0x80043284: return sub_80043284(owner, events);
    case 0x800476E8: return sub_800476E8(owner, events);
    case 0x80054E14: return sub_80054E14(owner, events);
    case 0x80056250: return sub_80056250(owner, events);
    case 0x8007B4B8: return level_sub_8007B4B8(owner, events);
    default:
        draft_fail_fast("Unbound LEVEL object callback", callback);
        return 0;
    }
}

uint32 level_object_touch_native(uint32 callback, uint32 owner, uint32 other)
{
    switch (callback) {
    case 0x80043AD4: return sub_80043AD4(owner, other);
    case 0x800476C4: return sub_800476C4(owner, other);
    case 0x8005291C: return sub_8005291C(owner, other);
    case 0x8005D32C: return sub_8005D32C(owner, other);
    case 0x8005E288: return sub_8005E288(owner, other);
    case 0x8007C030: return level_sub_8007C030(owner, other);
    case 0x80082E90: return level_sub_80082E90(owner, other);
    case 0x800830BC: return level_sub_800830BC(owner, other);
    case 0x800832C0: return level_sub_800832C0(owner);
    default:
        draft_fail_fast("Unbound LEVEL object callback", callback);
        return 0;
    }
}

