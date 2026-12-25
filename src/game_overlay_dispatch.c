#include "batch.h"

uint32 level2p_dispatch_native(uint32 address)
{
    switch (address) {
    case 0x8003EF14: level2p_sub_8003EF14(); return 0;
    case 0x80041628: multiplayer_initialize_audio(); return 0;
    case 0x800416A8: level2p_sub_800416A8(); return 0;
    case 0x800416E4: multiplayer_reset_sample_banks(); return 0;
    case 0x80041744: multiplayer_update_voices(); return 0;
    case 0x80041E7C: return (uint32)multiplayer_find_free_voice();
    case 0x8004294C: level2p_sub_8004294C(); return 0;
    case 0x80042B88: multiplayer_reset_bank_slots(); return 0;
    case 0x80042BC4: level2p_sub_80042BC4(); return 0;
    case 0x80046DD8: level2p_sub_80046DD8(); return 0;
    case 0x80048038: return level2p_sub_80048038();
    case 0x80049D88: level2p_sub_80049D88(); return 0;
    case 0x80049D90: multiplayer_continue_stream(); return 0;
    case 0x80049DF8: multiplayer_initialize_files(); return 0;
    case 0x80049E24: return level2p_sub_80049E24();
    case 0x8004A0BC: multiplayer_clear_file_cache(); return 0;
    case 0x8004A484: multiplayer_wait_for_read(); return 0;
    case 0x8004B01C: level2p_sub_8004B01C(); return 0;
    case 0x8004E66C: sub_8004E66C(); return 0;
    case 0x8004EB18: sub_8004EB18(); return 0;
    case 0x8004EB7C: sub_8004EB7C(); return 0;
    case 0x8004EBA8: level2p_sub_8004EBA8(); return 0;
    case 0x800504E0: return sub_800504E0();
    case 0x8005134C: sub_8005134C(); return 0;
    case 0x8005154C: sub_8005154C(); return 0;
    case 0x800515A4: sub_800515A4(); return 0;
    case 0x8005173C: sub_8005173C(); return 0;
    case 0x80053548: sub_80053548(); return 0;
    case 0x80053688: sub_80053688(); return 0;
    case 0x80053808: multiplayer_load_initial_compartments(); return 0;
    case 0x800538C0: return multiplayer_create_compartments();
    case 0x80053B04: multiplayer_reset_compartment_request(); return 0;
    case 0x80053B58: multiplayer_find_missing_compartments(); return 0;
    case 0x80053CF0: multiplayer_find_replaceable_compartments(); return 0;
    case 0x80053DF4: multiplayer_update_compartments(); return 0;
    case 0x80053FD8: multiplayer_reset_face_animations(); return 0;
    case 0x8005A1B0: return sub_8005A1B0();
    case 0x8005ABD0: sub_8005ABD0(); return 0;
    case 0x8005B00C: sub_8005B00C(); return 0;
    case 0x8005B490: sub_8005B490(); return 0;
    case 0x8005C7F0: level2p_sub_8005C7F0(); return 0;
    case 0x8005C828: level2p_sub_8005C828(); return 0;
    case 0x8005C830: level2p_sub_8005C830(); return 0;
    case 0x8005CAB8: level2p_sub_8005CAB8(); return 0;
    case 0x8005CB80: sub_8005CB80(); return 0;
    case 0x8005CBA8: level2p_sub_8005CBA8(); return 0;
    case 0x8005CBB8: level2p_sub_8005CBB8(); return 0;
    case 0x8005CC20: sub_8005CC20(); return 0;
    case 0x8005CCF4: level2p_sub_8005CCF4(); return 0;
    case 0x8005CFDC: level2p_reset_statistics(); return 0;
    case 0x8005D45C: sub_8005D45C(); return 0;
    case 0x8005D490: level2p_sub_8005D490(); return 0;
    case 0x8005D788: sub_8005D788(); return 0;
    case 0x8005D850: sub_8005D850(); return 0;
    case 0x8005D904: level2p_sub_8005D904(); return 0;
    case 0x8005D944: level2p_sub_8005D944(); return 0;
    case 0x8005D9F4: return level2p_sub_8005D9F4();
    case 0x8005DB48: return level2p_sub_8005DB48();
    case 0x8005F088: level2p_sub_8005F088(); return 0;
    case 0x8005F280: return level2p_sub_8005F280();
    case 0x8005F418: level2p_sub_8005F418(); return 0;
    case 0x8005F45C: sub_8005F45C(); return 0;
    case 0x8005F760: level2p_sub_8005F760(); return 0;
    case 0x8005F984: level2p_sub_8005F984(); return 0;
    case 0x80061250: return sub_80061250();
    case 0x800613D4: sub_800613D4(); return 0;
    case 0x80061430: return sub_80061430();
    case 0x8006145C: return sub_8006145C();
    case 0x800614FC: return sub_800614FC();
    case 0x800618D4: return sub_800618D4();
    case 0x800619A0: sub_800619A0(); return 0;
    case 0x800619D8: return sub_800619D8();
    case 0x80066C08: level2p_sub_80066C08(); return 0;
    case 0x80068C40: level2p_sub_80068C40(); return 0;
    case 0x8006EDF8: return level2p_sub_8006EDF8();
    case 0x8006F1DC: level2p_sub_8006F1DC(); return 0;
    case 0x8006F2D0: return level2p_sub_8006F2D0();
    case 0x8006F368: level2p_sub_8006F368(); return 0;
    case 0x8006F53C: level2p_sub_8006F53C(); return 0;
    case 0x8006FD40: level2p_sub_8006FD40(); return 0;
    case 0x80071C58: level2p_sub_80071C58(); return 0;
    case 0x80077BFC: level2p_sub_80077BFC(); return 0;
    case 0x8007863C: return level2p_sub_8007863C();
    case 0x8007D528: level2p_sub_8007D528(); return 0;
    case 0x8007D5E4: level2p_sub_8007D5E4(); return 0;
    case 0x80085F78: level2p_sub_80085F78(); return 0;
    case 0x800864D8: level2p_sub_800864D8(); return 0;
    case 0x800866F4: level2p_sub_800866F4(); return 0;
    case 0x80087870: return level2p_sub_80087870();
    case 0x80087A50: level2p_sub_80087A50(); return 0;
    case 0x80087CE0: level2p_sub_80087CE0(); return 0;
    case 0x80087D9C: level2p_sub_80087D9C(); return 0;
    case 0x80089004: sub_80089004(); return 0;
    case 0x80089030: level2p_sub_80089030(); return 0;
    case 0x800890E4: level2p_sub_800890E4(); return 0;
    case 0x80089158: multiplayer_reserve_music_blocks(); return 0;
    case 0x80089188: multiplayer_music_transfer_complete(); return 0;
    case 0x80089268: multiplayer_music_irq(); return 0;
    case 0x80089494: multiplayer_rewind_music(); return 0;
    case 0x800895F8: multiplayer_stop_music(); return 0;
    case 0x80089E74: level2p_sub_80089E74(); return 0;
    case 0x80089E7C: level2p_sub_80089E7C(); return 0;
    case 0x80089E84: return level2p_sub_80089E84();
    case 0x80089E8C: level2p_sub_80089E8C(); return 0;
    case 0x8008A62C: level2p_sub_8008A62C(); return 0;
    case 0x8008BCC4: sub_8008BCC4(); return 0;
    case 0x8008BCCC: sub_8008BCCC(); return 0;
    case 0x8008BCD4: level2p_sub_8008BCD4(); return 0;
    case 0x8008CD00: level2p_sub_8008CD00(); return 0;
    case 0x8008CDBC: level2p_sub_8008CDBC(); return 0;
    case 0x8008CE50: level2p_sub_8008CE50(); return 0;
    case 0x8008D008: level2p_sub_8008D008(); return 0;
    default:
        draft_fail_fast("Unbound LEVEL2P gateway ABI", address);
        return 0;
    }
}

void level2p_object_draw_native(uint32 callback, uint32 owner, uint32 view)
{
    switch (callback) {
    case 0x80044EB4: level2p_sub_80044EB4(owner, view); return;
    case 0x8004701C: sub_8004701C(owner); return;
    case 0x800503D8: sub_800503D8(owner, view); return;
    case 0x80050B9C: sub_80050B9C(owner, view); return;
    case 0x800536A8: sub_800536A8(owner, view); return;
    case 0x80065698: sub_80065698(owner, view); return;
    case 0x8006A9D4: level2p_sub_8006A9D4(owner, view); return;
    case 0x8006AE08: level2p_sub_8006AE08(owner, view); return;
    case 0x8006C13C: level2p_sub_8006C13C(owner, view); return;
    case 0x8006D634: level2p_sub_8006D634(owner, view); return;
    case 0x8006EB64: level2p_sub_8006EB64(owner, view); return;
    case 0x80077D70: level2p_sub_80077D70(owner, view); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}

void level2p_object_destroy_native(uint32 callback, uint32 owner)
{
    switch (callback) {
    case 0x80044FA4: level2p_sub_80044FA4(owner); return;
    case 0x80047DC8: level2p_sub_80047DC8(owner); return;
    case 0x80053798: multiplayer_release_compartments(owner); return;
    case 0x800653D8: sub_800653D8(owner); return;
    case 0x8006543C: sub_8006543C(owner); return;
    case 0x8006CCB8: level2p_sub_8006CCB8(owner); return;
    case 0x8006DEE4: level2p_sub_8006DEE4(owner); return;
    case 0x80077F84: level2p_sub_80077F84(owner); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}

void level2p_object_update_native(uint32 callback, uint32 owner)
{
    switch (callback) {
    case 0x80044818: level2p_sub_80044818(owner); return;
    case 0x80047BA0: level2p_sub_80047BA0(owner); return;
    case 0x800501F0: sub_800501F0(owner); return;
    case 0x80050A08: sub_80050A08(owner); return;
    case 0x80053688: sub_80053688(); return;
    case 0x8005AA78: sub_8005AA78(owner); return;
    case 0x8005C8A0: sub_8005C8A0(owner); return;
    case 0x8006B3F4: level2p_sub_8006B3F4(owner); return;
    case 0x8006B4BC: level2p_sub_8006B4BC(owner); return;
    case 0x8006C7EC: level2p_sub_8006C7EC(owner); return;
    case 0x8006DE44: level2p_sub_8006DE44(owner); return;
    case 0x8006EBF4: level2p_sub_8006EBF4(owner); return;
    case 0x8006EDD0: level2p_sub_8006EDD0(owner); return;
    case 0x80074648: level2p_sub_80074648(owner); return;
    case 0x80076414: level2p_sub_80076414(owner); return;
    case 0x800767D8: level2p_sub_800767D8(owner); return;
    case 0x800804C8: level2p_sub_800804C8(owner); return;
    case 0x80080508: level2p_sub_80080508(owner); return;
    case 0x800805C4: sub_800805C4(owner); return;
    case 0x80087880: level2p_sub_80087880(owner); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}

void level2p_object_events_native(uint32 callback, uint32 owner, uint32 events)
{
    switch (callback) {
    case 0x8004362C: sub_8004362C(owner, events); return;
    case 0x8007774C: level2p_sub_8007774C(owner, events); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}

void level2p_object_touch_native(uint32 callback, uint32 owner, uint32 other)
{
    switch (callback) {
    case 0x80043E7C: sub_80043E7C(owner, other); return;
    case 0x80078958: level2p_sub_80078958(owner, other); return;
    case 0x80080844: level2p_sub_80080844(owner, other); return;
    case 0x800808E8: level2p_sub_800808E8(owner, other); return;
    case 0x800809D8: level2p_sub_800809D8(owner, other); return;
    case 0x80080B00: level2p_sub_80080B00(owner, other); return;
    case 0x80080B98: level2p_sub_80080B98(owner, other); return;
    case 0x80080C30: level2p_sub_80080C30(owner, other); return;
    case 0x80080CC8: level2p_sub_80080CC8(owner, other); return;
    case 0x80080D60: level2p_sub_80080D60(owner, other); return;
    case 0x80080DF8: level2p_sub_80080DF8(owner, other); return;
    case 0x80080E90: level2p_sub_80080E90(owner, other); return;
    case 0x8008109C: level2p_sub_8008109C(owner, other); return;
    case 0x80081134: level2p_sub_80081134(owner, other); return;
    case 0x800811CC: level2p_sub_800811CC(owner, other); return;
    case 0x80081264: level2p_sub_80081264(owner, other); return;
    case 0x800812FC: level2p_sub_800812FC(owner, other); return;
    case 0x80081394: level2p_sub_80081394(owner, other); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}

void level2p_object_contact_native(uint32 callback, uint32 owner, uint32 shape, uint32 other, uint32 other_shape)
{
    switch (callback) {
    case 0x800441E0: level2p_sub_800441E0(owner, shape, other, other_shape); return;
    case 0x800443BC: level2p_sub_800443BC(owner, shape, other, other_shape); return;
    case 0x8004CC0C: level2p_sub_8004CC0C(owner, shape, other, other_shape); return;
    case 0x80078D50: level2p_sub_80078D50(owner, shape, other, other_shape); return;
    default:
        draft_fail_fast("Unbound LEVEL2P object callback", callback);
        return;
    }
}
