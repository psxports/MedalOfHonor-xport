#include "batch.h"

void level_object_update_native(uint32 callback, uint32 owner)
{
    switch (callback) {
    case 0x80044470: level_sub_80044470(owner); return;
    case 0x80046A88: level_sub_80046A88(owner); return;
    case 0x800473DC: level_sub_800473DC(owner); return;
    case 0x8004F488: sub_8004F488(owner); return;
    case 0x8004FC14: sub_8004FC14(owner); return;
    case 0x80053C00: sub_80053C00(owner); return;
    case 0x80054AB8: sub_80054AB8(owner); return;
    case 0x80055628: sub_80055628(owner); return;
    case 0x8005DA24: sub_8005DA24(owner); return;
    case 0x8005E4E4: sub_8005E4E4(owner); return;
    case 0x8005E61C: sub_8005E61C(owner); return;
    case 0x8005EDF8: sub_8005EDF8(owner); return;
    case 0x800611D0: sub_800611D0(owner); return;
    case 0x800701DC: level_sub_800701DC(owner); return;
    case 0x800702A4: sub_800702A4(owner); return;
    case 0x800715D4: sub_800715D4(owner); return;
    case 0x80073B08: level_sub_80073B08(owner); return;
    case 0x8007485C: sub_8007485C(owner); return;
    case 0x80074A38: sub_80074A38(owner); return;
    case 0x80079A50: level_sub_80079A50(owner); return;
    case 0x8007A32C: level_sub_8007A32C(owner); return;
    case 0x8007A6B0: level_sub_8007A6B0(owner); return;
    case 0x80082E88: level_sub_80082E88(owner); return;
    case 0x80087FA0: level_sub_80087FA0(owner); return;
    case 0x8008FDF8: sub_8008FDF8(owner); return;
    default:
        draft_fail_fast("Unbound LEVEL lifecycle callback", callback);
        return;
    }
}

void level_object_draw_native(uint32 callback, uint32 owner, uint32 view)
{
    switch (callback) {
    case 0x80044B0C: level_sub_80044B0C(owner, view); return;
    case 0x80046DD4: level_sub_80046DD4(owner); return;
    case 0x8004F670: sub_8004F670(owner, view); return;
    case 0x8004FDA8: sub_8004FDA8(owner, view); return;
    case 0x80053C20: sub_80053C20(owner, view); return;
    case 0x80054B80: sub_80054B80(owner, view); return;
    case 0x8005608C: sub_8005608C(owner, view); return;
    case 0x8005D8B0: sub_8005D8B0(owner, view); return;
    case 0x8005E760: sub_8005E760(owner); return;
    case 0x8006A5B4: sub_8006A5B4(owner, view); return;
    case 0x8006F7BC: level_sub_8006F7BC(owner, view); return;
    case 0x8006FBF0: sub_8006FBF0(owner, view); return;
    case 0x80070F24: sub_80070F24(owner, view); return;
    case 0x800732F8: level_sub_800732F8(owner, view); return;
    case 0x800747CC: sub_800747CC(owner, view); return;
    case 0x8007B8F4: level_sub_8007B8F4(owner, view); return;
    case 0x8009053C: sub_8009053C(owner, view); return;
    default:
        draft_fail_fast("Unbound LEVEL lifecycle callback", callback);
        return;
    }
}

void level_object_destroy_native(uint32 callback, uint32 owner)
{
    switch (callback) {
    case 0x80044BE4: level_sub_80044BE4(owner); return;
    case 0x800475C4: sub_800475C4(owner); return;
    case 0x80053D40: level_release_compartments(owner); return;
    case 0x80054D70: sub_80054D70(owner); return;
    case 0x80056288: sub_80056288(owner); return;
    case 0x8005F008: sub_8005F008(owner); return;
    case 0x8006A318: sub_8006A318(owner); return;
    case 0x8006A37C: sub_8006A37C(owner); return;
    case 0x8007192C: sub_8007192C(owner); return;
    case 0x8007BA00: level_sub_8007BA00(owner); return;
    case 0x80090578: sub_80090578(owner); return;
    default:
        draft_fail_fast("Unbound LEVEL lifecycle callback", callback);
        return;
    }
}

