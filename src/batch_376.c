#include "batch.h"

void shell_screen_call_native(uint32 callback, uint32 screen)
{
    switch (callback) {
    case 0x8003DF34u: shell_sub_8003DF34(screen); return;
    case 0x8003DF68u: shell_sub_8003DF68(screen); return;
    case 0x8003DF8Cu: shell_sub_8003DF8C(screen); return;
    case 0x8003E994u: shell_sub_8003E994(screen); return;
    case 0x8003EF24u: shell_sub_8003EF24(screen); return;
    case 0x8003F014u: shell_sub_8003F014(screen); return;
    case 0x8003F038u: shell_sub_8003F038(screen); return;
    case 0x8003FA7Cu: shell_sub_8003FA7C(screen); return;
    case 0x8003FFDCu: sub_8003FFDC(screen); return;
    case 0x800400ACu: shell_sub_800400AC(screen); return;
    case 0x800400D0u: shell_sub_800400D0(screen); return;
    case 0x80040FBCu: sub_80040FBC(screen); return;
    case 0x800419E8u: shell_sub_800419E8(screen); return;
    case 0x80041DF0u: shell_sub_80041DF0(screen); return;
    case 0x80041E44u: shell_sub_80041E44(screen); return;
    case 0x800429A0u: native_render_movie_screen(screen); return;
    case 0x80042ED4u: shell_sub_80042ED4(screen); return;
    case 0x80042F40u: shell_sub_80042F40(screen); return;
    case 0x80042F64u: shell_sub_80042F64(screen); return;
    case 0x80043138u: shell_sub_80043138(screen); return;
    case 0x800437A4u: shell_sub_800437A4(screen); return;
    case 0x80043850u: shell_sub_80043850(screen); return;
    case 0x80043874u: shell_sub_80043874(screen); return;
    case 0x800448BCu: shell_sub_800448BC(screen); return;
    case 0x80046914u: sub_80046914(screen); return;
    case 0x80046BECu: sub_80046BEC(screen); return;
    case 0x80046D2Cu: sub_80046D2C(screen); return;
    case 0x80048A10u: shell_sub_80048A10(screen); return;
    case 0x8004E664u: sub_8004E664(screen); return;
    case 0x8004E980u: sub_8004E980(screen); return;
    case 0x8004E9A4u: sub_8004E9A4(screen); return;
    case 0x8004F5A8u: sub_8004F5A8(screen); return;
    case 0x8004FDACu: sub_8004FDAC(screen); return;
    case 0x8004FF0Cu: sub_8004FF0C(screen); return;
    case 0x8004FF30u: sub_8004FF30(screen); return;
    case 0x80051A50u: sub_80051A50(screen); return;
    case 0x800564ACu: sub_800564AC(screen); return;
    case 0x800565D8u: sub_800565D8(screen); return;
    case 0x800565FCu: sub_800565FC(screen); return;
    case 0x80056A04u: sub_80056A04(screen); return;
    case 0x80057DCCu: sub_80057DCC(screen); return;
    case 0x80057F64u: sub_80057F64(screen); return;
    case 0x80057F88u: sub_80057F88(screen); return;
    case 0x800583A8u: sub_800583A8(screen); return;
    case 0x80058CC8u: shell_sub_80058CC8(screen); return;
    case 0x80058F8Cu: shell_sub_80058F8C(screen); return;
    case 0x80058FB0u: shell_sub_80058FB0(screen); return;
    case 0x8005A1ECu: shell_sub_8005A1EC(screen); return;
    case 0x8005A99Cu: sub_8005A99C(screen); return;
    case 0x8005AD4Cu: sub_8005AD4C(screen); return;
    case 0x8005AD70u: sub_8005AD70(screen); return;
    case 0x8005BE70u: sub_8005BE70(screen); return;
    case 0x8005C39Cu: sub_8005C39C(screen); return;
    case 0x8005C400u: sub_8005C400(screen); return;
    case 0x8005C424u: sub_8005C424(screen); return;
    case 0x8005CDA8u: sub_8005CDA8(screen); return;
    case 0x800640A0u: progress_enter_screen(screen, 0); return;
    case 0x80066E08u: sub_80066E08(screen); return;
    case 0x80066EA4u: sub_80066EA4(screen); return;
    case 0x80066EC8u: sub_80066EC8(screen); return;
    case 0x8006743Cu: sub_8006743C(screen); return;
    case 0x80067A9Cu: sub_80067A9C(screen); return;
    case 0x80067AE4u: sub_80067AE4(screen); return;
    case 0x80067B08u: sub_80067B08(screen); return;
    case 0x800684C0u: sub_800684C0(screen); return;
    case 0x80068C9Cu: sub_80068C9C(screen); return;
    case 0x80069230u: sub_80069230(screen); return;
    case 0x80069254u: sub_80069254(screen); return;
    case 0x80069924u: sub_80069924(screen); return;
    case 0x80069EE4u: sub_80069EE4(screen); return;
    case 0x8006A2D8u: sub_8006A2D8(screen); return;
    case 0x8006A2FCu: sub_8006A2FC(screen); return;
    case 0x8006A5DCu: sub_8006A5DC(screen); return;
    case 0x8006AB0Cu: sub_8006AB0C(screen); return;
    case 0x8006ABA4u: sub_8006ABA4(screen); return;
    case 0x8006ABC8u: sub_8006ABC8(screen); return;
    case 0x8006C018u: sub_8006C018(screen); return;
    case 0x8006C858u: sub_8006C858(screen); return;
    case 0x8006CA5Cu: sub_8006CA5C(screen); return;
    case 0x8006CA80u: sub_8006CA80(screen); return;
    case 0x8006CC78u: sub_8006CC78(screen); return;
    case 0x8006D050u: sub_8006D050(screen); return;
    case 0x8006D370u: sub_8006D370(screen); return;
    case 0x8006D394u: sub_8006D394(screen); return;
    case 0x8006D5DCu: sub_8006D5DC(screen); return;
    case 0x8006D9D0u: progress_enter_screen(screen, 1); return;
    case 0x8006FCC4u: sub_8006FCC4(screen); return;
    case 0x8006FD3Cu: sub_8006FD3C(screen); return;
    case 0x8006FD60u: sub_8006FD60(screen); return;
    case 0x80070620u: sub_80070620(screen); return;
    case 0x80070BDCu: sub_80070BDC(screen); return;
    case 0x80070CBCu: sub_80070CBC(screen); return;
    case 0x80070D00u: sub_80070D00(screen); return;
    case 0x80071DB0u: sub_80071DB0(screen); return;
    case 0x800722C8u: sub_800722C8(screen); return;
    case 0x80072310u: sub_80072310(screen); return;
    case 0x80072334u: sub_80072334(screen); return;
    case 0x80072AE4u: sub_80072AE4(screen); return;
    case 0x80072FBCu: sub_80072FBC(screen); return;
    case 0x800730F4u: sub_800730F4(screen); return;
    case 0x80073138u: sub_80073138(screen); return;
    case 0x80074A98u: sub_80074A98(screen); return;
    case 0x80074F9Cu: sub_80074F9C(screen); return;
    case 0x80074FF0u: sub_80074FF0(screen); return;
    case 0x80075130u: sub_80075130(screen); return;
    case 0x80076330u: sub_80076330(screen); return;
    default:
        draft_fail_fast("Unknown SHELL screen lifecycle callback", callback);
    }
}

uint32 shell_screen_result_native(uint32 callback, uint32 screen)
{
    switch (callback) {
    case 0x8003E9B8u: return sub_8003E9B8(screen);
    case 0x8003FAA0u: return shell_sub_8003FAA0(screen);
    case 0x800410BCu: return sub_800410BC(screen);
    case 0x8004315Cu: return sub_8004315C(screen);
    case 0x800448E0u: return sub_800448E0(screen);
    case 0x80048A34u: return sub_80048A34(screen);
    case 0x8004F72Cu: return sub_8004F72C(screen);
    case 0x80051A74u: return sub_80051A74(screen);
    case 0x80056A28u: return sub_80056A28(screen);
    case 0x80058444u: return sub_80058444(screen);
    case 0x8005A430u: return sub_8005A430(screen);
    case 0x8005BE94u: return sub_8005BE94(screen);
    case 0x8005CDCCu: return sub_8005CDCC(screen);
    case 0x80067584u: return sub_80067584(screen);
    case 0x800684E4u: return sub_800684E4(screen);
    case 0x80069948u: return sub_80069948(screen);
    case 0x8006A600u: return sub_8006A600(screen);
    case 0x8006C03Cu: return sub_8006C03C(screen);
    case 0x8006CC9Cu: return sub_8006CC9C(screen);
    case 0x8006D600u: return sub_8006D600(screen);
    case 0x80070644u: return sub_80070644(screen);
    case 0x80071EE8u: return sub_80071EE8(screen);
    case 0x80072B08u: return sub_80072B08(screen);
    case 0x80074BD0u: return sub_80074BD0(screen);
    case 0x80076354u: return sub_80076354(screen);
    default:
        draft_fail_fast("Unknown SHELL screen result callback", callback);
        return 0u;
    }
}

void shell_screen_event_native(uint32 callback, uint32 screen, uint32 result)
{
    switch (callback) {
    case 0x8003DFBCu: sub_8003DFBC(screen, result); return;
    case 0x8003F6ECu: shell_sub_8003F6EC(screen, result); return;
    case 0x80040100u: sub_80040100(screen, result); return;
    case 0x80041E68u: sub_80041E68(screen); return;
    case 0x80042F94u: sub_80042F94(screen, result); return;
    case 0x800438A4u: sub_800438A4(screen, result); return;
    case 0x80046D5Cu: sub_80046D5C(screen, result); return;
    case 0x8004E9D4u: sub_8004E9D4(screen, result); return;
    case 0x8004FF60u: sub_8004FF60(screen, result); return;
    case 0x8005662Cu: sub_8005662C(screen, result); return;
    case 0x80057FB8u: sub_80057FB8(screen, result); return;
    case 0x80059030u: shell_sub_80059030(screen, result); return;
    case 0x8005ADA0u: sub_8005ADA0(screen, result); return;
    case 0x8005C5D0u: sub_8005C5D0(screen, result); return;
    case 0x80066EF8u: sub_80066EF8(screen, result); return;
    case 0x80067C74u: sub_80067C74(screen, result); return;
    case 0x80069284u: sub_80069284(screen, result); return;
    case 0x8006A32Cu: sub_8006A32C(screen, result); return;
    case 0x8006B664u: sub_8006B664(screen, result); return;
    case 0x8006CAB0u: sub_8006CAB0(screen, result); return;
    case 0x8006D3C4u: sub_8006D3C4(screen, result); return;
    case 0x8006FD90u: sub_8006FD90(screen, result); return;
    case 0x80071B00u: sub_80071B00(screen, result); return;
    case 0x80072754u: sub_80072754(screen, result); return;
    case 0x8007452Cu: sub_8007452C(screen, result); return;
    case 0x80075160u: sub_80075160(screen, result); return;
    default:
        draft_fail_fast("Unknown SHELL screen event callback", callback);
    }
}
