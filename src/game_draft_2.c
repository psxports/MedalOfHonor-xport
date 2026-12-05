#include "psx.h"
#include "psx_gpu.h"
#include "psx_spu.h"
#include "psx_stream.h"
#include "game_draft_signatures.h"
#include "batch.h"
#include <string.h>

/* Unverified draft C, integration and adapters are deferred */

uint32 sub_8001AC88(uint32 string)
{
    FUNCTION_MARKER(0x8001AC88, "SLUS_009.74");
    if (!string)
        return 0;
    return strlen_guest(string);
}

void sub_8001D0CC(uint32 destination, uint32 words)
{
    uint32 bytes;
    void *native_destination;
    FUNCTION_MARKER(0x8001D0CC, "SLUS_009.74");
    if (!words)
        return;
    if (words > 0x3FFFFFFF || (destination & 3))
        xport_unimplemented_failfast();
    bytes = words * 4;
    native_destination = psx_addr(destination, bytes);
    if (!native_destination)
        xport_unimplemented_failfast();
    memset(native_destination, 0, bytes);
}

uint32 sub_80023CDC(uint32 result)
{
    FUNCTION_MARKER(0x80023CDC, "SLUS_009.74");
    return sub_800272BC(1, result);
}

uint32 sub_80023CAC(uint32 result)
{
    FUNCTION_MARKER(0x80023CAC, "SLUS_009.74");
    return sub_8002703C(1, result);
}
uint32 sub_80028A74(uint32 mode, uint32 result)
{
    FUNCTION_MARKER(0x80028A74, "SLUS_009.74");
    return sub_800272BC(mode, result);
}
uint32 sub_80023C08(void)
{
    FUNCTION_MARKER(0x80023C08u, "SLUS_009.74");
    return r_u32(0x800345D4u);
}
uint32 sub_80023BF8(void)
{
    FUNCTION_MARKER(0x80023BF8u, "SLUS_009.74");
    w_u32(0x800345D4u, 1u);
    return 1u;
}
void sub_80022E08(uint32 a0)
{
    FUNCTION_MARKER(0x80022E08u, "SLUS_009.74");
    w_u32(0x800D0A78u, a0);
}

uint32 sub_80022E48(void)
{
    FUNCTION_MARKER(0x80022E48u, "SLUS_009.74");
    return 0x80034602u;
}

uint32 sub_80022E20(uint32 a0)
{
    FUNCTION_MARKER(0x80022E20u, "SLUS_009.74");
    return r_u32(0x800345F4u + (a0 << 2));
}

uint32 sub_8001E0EC(uint32 a0)
{
    uint32 previous;
    FUNCTION_MARKER(0x8001E0ECu, "SLUS_009.74");
    previous = r_u32(0x8003504Cu);
    w_u32(0x8003504Cu, a0);
    return previous;
}

uint32 sub_8002AE48(uint32 a0)
{
    uint32 previous;
    FUNCTION_MARKER(0x8002AE48u, "SLUS_009.74");
    previous = r_u32(0x800D0A88u);
    w_u32(0x800D0A88u, a0);
    return previous;
}

uint32 sub_80025130(uint32 a0, uint32 a1)
{
    w_u8(a0 + 55u, 67u);
    w_u32(a0 + 44u, a0 + 36u);
    w_u8(a0 + 36u, (uint8)a1);
    w_u8(a0 + 54u, 1u);
    return 1u;
}

uint32 sub_80017D68(uint32 dfe, uint32 dtd, uint32 tpage)
{
    FUNCTION_MARKER(0x80017D68, "SLUS_009.74");
    return psx_draw_mode(dfe, dtd, tpage);
}

uint32 sub_80021888(void)
{
    uint32 target = r_u32(0x800302D0u);
    uint32 value = (r_u32(target) & 0xF0FFFFFFu) | 0x20000000u;
    w_u32(target, value);
    return value;
}

uint32 sub_8001CB08(uint32 a0)
{
    FUNCTION_MARKER(0x8001CB08u, "SLUS_009.74");
    return vsync_callback_image_guest(4u, a0, NULL);
}

uint32 sub_8001CAD8(uint32 argument0, uint32 argument1)
{
    FUNCTION_MARKER(0x8001CAD8u, "SLUS_009.74");
    return dma_callback_image_guest(argument0, argument1, NULL);
}

uint32 sub_8001AD98(void)
{
    FUNCTION_MARKER(0x8001AD98u, "SLUS_009.74");
    sdk_ds_stop_native();
    sdk_ds_command_queue_flush_native();
    sub_80022600();
    return sub_80023BF8();
}

uint32 native_cd_stop(void)
{
    /* Synchronous native reads have no CD interrupt pipeline to stop */
    w_u32(0x800345D4u, 0u);
    w_u32(0x80035044u, 0u);
    w_u32(0x80035048u, 0u);
    return native_cd_reset();
}

uint32 sub_80022D34(void)
{
    FUNCTION_MARKER(0x80022D34u, "SLUS_009.74");
    w_u32(0x800345D4u, 0u);
    sub_80027A18();
    w_u32(0x80035044u, 0u);
    w_u32(0x80035048u, 0u);
    return sub_8001CB3C(0u, 0u);
}

void sub_80018794(uint32 source)
{
    FUNCTION_MARKER(0x80018794, "SLUS_009.74");
    if (!gpu_port_write(4, 0x04000002))
        draft_fail_fast("Unsupported GPU linked mode", 0x80018794);
    gpu_submit_linked_guest_native(source);
}

uint32 sub_8001AEE8(uint32 a0)
{
    uint32 minute = r_u8(a0), second = r_u8(a0 + 1u), frame = r_u8(a0 + 2u);
    return 75u * (60u * (10u * (minute >> 4) + (minute & 15u))
        + 10u * (second >> 4) + (second & 15u))
        + 10u * (frame >> 4) + (frame & 15u) - 150u;
}

uint32 sub_8001F740(uint32 first_high_product, uint32 first_dividend, uint32 second_high_product, uint32 second_dividend)
{
    /* TODO Callers must recover these nonstandard incoming carriers */
    uint32 left = (uint32)((sint32)(first_high_product + first_dividend) >> 6) - (uint32)((sint32)first_dividend >> 31);
    uint32 right = (uint32)((sint32)(second_high_product + second_dividend) >> 6) - (uint32)((sint32)second_dividend >> 31);
    w_u32(0x800D1590u, 6u);
    w_u16(0x800D1598u, (uint16)left);
    w_u16(0x800D159Au, (uint16)right);
    return draft_missing_call(0x80028F40u, 0x800D1590u, second_high_product, (uint32)((sint32)second_dividend >> 31));
}

void sub_80020138(void)
{
    FUNCTION_MARKER(0x80020138, "SLUS_009.74");
    sub_8001FF08(0);
}

void sub_8001F17C(void)
{
    FUNCTION_MARKER(0x8001F17C, "SLUS_009.74");
    StUnSetRing();
}

uint32 sub_80016CD4(uint32 a0)
{
    uint32 previous = r_u8(0x8002DF1Au);
    w_u8(0x8002DF1Au, (uint8)a0);
    if (a0 & 255u)
        draft_indirect_call(r_u32(0x8002DF14u), 0x800147E8u,
            r_u8(0x8002DF1Au), r_u8(0x8002DF18u), r_u8(0x8002DF1Bu));
    return previous;
}

void sub_80016DA0(uint32 enabled)
{
    FUNCTION_MARKER(0x80016DA0, "SLUS_009.74");
    SetDispMask(enabled != 0);
}

uint32 sub_80016FBC(uint32 a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 table, color;
    sub_80016EA0(0x80014890u, a0);
    color = ((a3 & 255u) << 16) | ((a2 & 255u) << 8) | (a1 & 255u);
    table = r_u32(0x8002DF10u);
    return draft_indirect_call(r_u32(table + 8u), r_u32(table + 12u), a0, 8u, color);
}

uint32 sub_8001704C(uint32 rectangle, uint32 pixels)
{
    PSX_RECT *area;
    uint32 *source;
    sint32 width, height;
    uint32 bytes;
    FUNCTION_MARKER(0x8001704C, "SLUS_009.74");
    width = r_s16(rectangle + 4);
    height = r_s16(rectangle + 6);
    if (width < 0 || height < 0)
        draft_fail_fast("Unsupported image upload extent", rectangle);
    bytes = (uint32)width * (uint32)height * 2;
    area = psx_addr(rectangle, 8);
    source = psx_addr(pixels, bytes ? bytes : 1);
    if (!area || !source || (rectangle & 1) || (pixels & 3))
        draft_fail_fast("Invalid image upload span", rectangle);
    return LoadImagePSX(area, source);
}

uint32 sub_800172E0(uint32 ot, uint32 incoming_v0)
{
    uint32 table;
    /* TODO Recover the debug-level value carried in incoming v0 at callers */
    if (incoming_v0 >= 2u)
        draft_indirect_call(r_u32(0x8002DF14u), 0x800148FCu, ot);
    table = r_u32(0x8002DF10u);
    return draft_indirect_call(r_u32(table + 8u), r_u32(table + 24u), ot, 0u, 0u);
}

uint32 sub_8002178C(uint32 a0, uint32 a1)
{
    uint32 alignment, shifted;
    if (r_u32(0x800302E0u))
    {
        alignment = r_u32(0x800302E8u);
        if (!alignment)
        {
            /* TODO Map the original BREAK 7 exception */
            return draft_missing_call(0x800217B8u);
        }
        if (a1 % alignment) a1 = (a1 + alignment) & ~r_u32(0x800302ECu);
    }
    shifted = a1 >> (r_u32(0x800302E4u) & 31u);
    if (a0 == 0xFFFFFFFEu) return a1;
    if (a0 == 0xFFFFFFFFu) return shifted & 0xFFFFu;
    w_u16(r_u32(0x800302BCu) + (a0 << 1), (uint16)shifted);
    return a1;
}

uint32 sub_80027A18(void)
{
    w_u8(r_u32(0x80035308u), 1u);
    while (r_u8(r_u32(0x8003530Cu)) & 7u)
    {
        w_u8(r_u32(0x80035308u), 1u);
        w_u8(r_u32(0x8003530Cu), 7u);
        w_u8(r_u32(0x80035318u), 7u);
    }
    w_u8(0x80035322u, 0u);
    w_u8(0x80035321u, r_u8(0x80035322u));
    w_u8(0x80035320u, 2u);
    w_u8(r_u32(0x80035308u), 0u);
    w_u8(r_u32(0x8003530Cu), 0u);
    w_u32(r_u32(0x80035310u), 4901u);
    return 4901u;
}

uint32 sub_80022BBC(void)
{
    FUNCTION_MARKER(0x80022BBC, "SLUS_009.74");
    ds_require_native_callback_profile();
    sub_80027BDC();
    sdk_cd_initialize_volume_native();
    w_u32(0x800D0A78, 0);
    w_u32(0x800D0A74, r_u32(0x800D0A78));
    w_u32(0x800D0A70, 0);
    sub_80022C54();
    sub_80019710(0);
    CdSyncCallback(cd_callback_image_native(0x800233D4, "SLUS_009.74"));
    CdReadyCallback(cd_callback_image_native(0x80023A3C, "SLUS_009.74"));
    sub_8001CB3C(0, 0x8002307C);
    w_u32(0x80035064, 1);
    w_u32(0x800345D4, 1);
    return 1;
}

uint32 sub_80022C54(void)
{
    uint32 i;
    w_u32(0x800345D4u, 0u);
    w_u8(0x800345D8u, 0u);
    for (i = 0; i < 4u; ++i) w_u8(0x800345DCu - i, 0u);
    w_u32(0x800345E0u, 0u);
    for (i = 0; i < 8u; ++i) w_u8(0x800345EBu - i, 0u);
    w_u32(0x800345F4u, 2u);
    w_u32(0x800345F8u, 14u);
    w_u8(0x800345ECu, 0u);
    w_u32(0x800345F0u, 0u);
    w_u32(0x800345FCu, 21u);
    w_u8(0x80034600u, 0u);
    w_u8(0x80034601u, 0u);
    sub_8001ADD8(0u, 0x80034602u);
    w_u8(0x80034606u, 0u);
    w_u8(0x80034607u, 0u);
    for (i = 0u; i < 4u; ++i) w_u8(0x80034608u + i, 0u);
    w_u32(0x8003460Cu, 0u);
    w_u32(0x80034610u, 1u);
    w_u32(0x80034614u, 0u);
    w_u32(0x8003461Cu, 0u);
    w_u32(0x80034618u, 0u);
    w_u32(0x80034620u, 0u);
    w_u8(0x80034624u, 0u);
    w_u8(0x80034625u, 0u);
    return 1u;
}

uint32 sub_80037BB4(uint32 left, uint32 right)
{
    uint32 left_size, size, left_word, right_word, left_byte, right_byte;
    FUNCTION_MARKER(0x80037BB4, "SLUS_009.74");
    left_size = sub_8001AC88(left);
    size = sub_8001AC88(right);
    if (left_size != size) return 0;
    while (size >= 4)
    {
        left_word = r_u32(left);
        left += 4;
        right_word = r_u32(right);
        right += 4;
        if (left_word != right_word) return 0;
        size -= 4;
    }
    while (size != 0)
    {
        right_byte = r_u8(right);
        ++right;
        left_byte = r_u8(left);
        ++left;
        if (left_byte != right_byte) return 0;
        --size;
    }
    return 1;
}

uint32 sub_80023AD0(uint32 a0, uint32 a1)
{
    uint32 offset = 0u, byte;
    if ((a0 & 255u) != 5u)
    {
        offset = r_u32(0x800346A8u + (r_u8(0x800345D8u) << 2)) - 1u;
        if ((sint32)offset < 0) return a1 + offset;
    }
    byte = r_u8(a1 + offset);
    w_u8(0x80034608u, (uint8)(byte >> 7));
    w_u8(0x80034609u, (uint8)((byte >> 6) & 1u));
    w_u8(0x8003460Au, (uint8)((byte >> 5) & 1u));
    w_u8(0x8003460Bu, (uint8)((byte >> 1) & 1u));
    w_u8(0x800345ECu, (uint8)byte);
    sub_80023C60(0x800345E4u, a1);
    /* The copy loop returns zero; a null source leaves the status bit */
    return a1 ? 0u : ((byte >> 5) & 1u);
}

uint32 sub_80023A3C(uint32 a0, uint32 a1)
{
    uint32 result;
    sub_80023AD0(a0 & 255u, a1);
    if (r_u8(0x800345ECu) & 16u)
    {
        w_u32(0x800345F4u, 2u);
        w_u32(0x800345F8u, 12u);
    }
    result = r_u32(0x800D0A78u);
    if (result)
    {
        result = r_u32(0x800345D4u);
        if (result) return draft_indirect_call(r_u32(0x800D0A78u), a0 & 255u, a1);
    }
    return result;
}

uint32 sub_800234E4(uint32 a0, uint32 a1)
{
    uint32 command = 0u, result, status;
    if ((a0 & 255u) != 2u)
    {
        status = r_u8(0x800345ECu);
        w_u32(0x800345F4u, (status & 16u) ? 2u : 1u);
        w_u32(0x800345F8u, (status & 16u) ? 12u : 11u);
    }
    else if ((command = r_u8(0x800345D8u)) == 14u)
    {
        if ((r_u8(0x80034601u) ^ r_u8(0x800345D9u)) & 128u)
        {
            w_u32(0x800345F8u, 15u); w_u32(0x800345F4u, 2u); w_u32(0x80034614u, 3u);
        }
        else { w_u32(0x800345F4u, 1u); w_u32(0x800345F8u, 11u); }
        w_u8(0x80034601u, r_u8(0x800345D9u));
    }
    else if (command == 3u || command == 6u || command == 27u)
    {
        w_u32(0x800345F8u, command == 3u ? 16u : 17u);
        w_u32(0x800345F4u, 2u); w_u8(0x80034607u, (uint8)command); w_u32(0x80034620u, 1200u);
    }
    else
    {
        command = r_u8(0x800345D8u);
        if (command == 2u)
        {
            uint32 bytes = r_u32(0x800345DCu) << 24;
            bytes |= r_u32(0x800345D8u) >> 8;
            w_masked_u32(0x80034604u, bytes >> 16, 3u);
            w_masked_u32(0x80034600u, bytes << 16, 12u);
        }
        if (command == 3u || command == 6u || command == 27u)
            w_u8(0x80034607u, r_u8(0x800345D8u));
        if (command == 21u || command == 22u) w_u8(0x80034606u, r_u8(0x800345D8u));
        w_u32(0x800345F4u, 1u); w_u32(0x800345F8u, 11u);
    }
    result = r_u32(0x800D0A74u);
    if (result)
    {
        result = r_u32(0x800345D4u);
        if (result) return draft_indirect_call(r_u32(0x800D0A74u), a0 & 255u, a1);
    }
    return result;
}

uint32 sub_80022EA4(uint32 a0, uint32 a1)
{
    uint32 command, timeout;
    sub_80027A18();
    w_u8(0x800345D8u, (uint8)a0);
    if (a1)
    {
        sub_80023C18(0x800345D9u, a1);
        w_u32(0x800345E0u, 0x800345D9u);
    }
    else w_u32(0x800345E0u, 0u);
    command = r_u8(0x800345D8u);
    timeout = r_u32(0x80034628u + (command << 2));
    w_u32(0x80034618u, timeout ? 60u * timeout : 30u);
    w_u32(0x8003461Cu, 0u);
    if ((command == 8u && r_u8(0x8003460Bu) != 1u)
        || (command == 7u && r_u8(0x8003460Bu) == 1u)
        || (command == 9u && r_u8(0x80034624u) && r_u8(0x80034625u) == command))
        w_u8(0x800345D8u, 1u);
    if (r_u8(0x800345D8u) == 1u)
    {
        w_u32(0x800345E0u, 0u);
        timeout = r_u32(0x8003462Cu);
        w_u32(0x80034618u, timeout ? 60u * timeout : 30u);
    }
    if (sub_80027584(r_u8(0x800345D8u), r_u32(0x800345E0u), 0u, 1u))
    {
        w_u32(0x8003461Cu, 0u); w_u32(0x80034618u, 0u);
        return 0u;
    }
    command = r_u8(0x800345D8u);
    w_u8(0x80034600u, (uint8)command);
    if (command != 1u) { w_u8(0x80034625u, (uint8)command); w_u8(0x80034624u, 0u); }
    return 1u;
}

uint32 sub_8002AD00(uint32 a0)
{
    /* Continued from the existing character-output draft without saved-register bookkeeping */
    uint32 result, count;
    if ((a0 & 255u) == 9u)
    {
        do { sub_8002AD00(32u); result = r_u32(0x800358ECu) & 7u; } while (result);
        return result;
    }
    if ((a0 & 255u) == 10u)
    {
        sub_8002AD00(13u);
        w_u32(0x800358ECu, 0u);
    }
    else if (r_u8(0x8002F29Du + (a0 & 255u)) & 0x97u)
        w_u32(0x800358ECu, r_u32(0x800358ECu) + 1u);
    count = r_u32(0x800358F0u);
    if ((sint32)count >= 32)
    {
        /* TODO Bind write with the original fd, guest buffer and byte count */
        draft_missing_call(0x80028264u, 1u, 0x800D1798u, count);
        w_u32(0x800358F0u, 0u);
    }
    result = r_u32(0x800358F0u);
    w_u8(0x800D1798u + result, (uint8)a0);
    w_u32(0x800358F0u, ++result);
    return result;
}

uint32 sub_80016B60(uint32 mode)
{
    FUNCTION_MARKER(0x80016B60, "SLUS_009.74");
    return ResetGraph((sint32)mode);
}

uint32 sub_80018AE0(void)
{
    const GpuPsyqSubmit *profile;
    sint32 result;
    FUNCTION_MARKER(0x80018AE0, "SLUS_009.74");
    profile = gpu_queue_profile_native();
    if (!profile || !profile->driver)
        draft_fail_fast("Unbound GPU queue profile", 0x80018AE0);
    result = gpu_psyq_queue_pump(profile->driver);
    if (result < 0)
        draft_fail_fast("Unsupported GPU queue pump", 0x80018AE0);
    return result;
}

uint32 sub_80018E7C(uint32 a0)
{
    uint32 pending;
    if (a0)
    {
        pending = (r_u32(0x8002E040u) - r_u32(0x8002E044u)) & 63u;
        if (pending) sub_80018AE0();
        if ((r_u32(r_u32(0x8002E02Cu)) & 0x01000000u)
            || !(r_u32(r_u32(0x8002E020u)) & 0x04000000u))
            return pending ? pending : 1u;
        return pending;
    }
    sub_80018FB8();
    while (r_u32(0x8002E040u) != r_u32(0x8002E044u))
    {
        sub_80018AE0();
        if (sub_80018FEC()) return 0xFFFFFFFFu;
    }
    for (;;)
    {
        if (!(r_u32(r_u32(0x8002E02Cu)) & 0x01000000u)
            && (r_u32(r_u32(0x8002E020u)) & 0x04000000u)) return 0u;
        if (sub_80018FEC()) return 0xFFFFFFFFu;
    }
}

uint32 sub_80017F6C(uint32 a0, uint32 a1)
{
    uint32 target = r_u32(0x8002E03Cu);
    w_u32(target, r_u32(target) | 0x08000000u);
    w_u32(r_u32(0x8002E038u), 0u);
    w_u32(r_u32(0x8002E030u), a0 + (a1 << 2) - 4u);
    w_u32(r_u32(0x8002E034u), a1);
    w_u32(r_u32(0x8002E038u), 0x11000002u);
    sub_80018FB8();
    while (r_u32(r_u32(0x8002E038u)) & 0x01000000u)
        if (sub_80018FEC()) return 0xFFFFFFFFu;
    return a1;
}

uint32 sub_80025464(uint32 a0)
{
    uint32 skip = 0u, output, callback_mode, callback;
    FUNCTION_MARKER(0x80025464u, "SLUS_009.74");
    if (r_u32(0x80034780u) && (r_u8(r_u32(a0 + 60u)) >> 4) == 8u)
        skip = r_u8(a0 + 55u) == 0u;
    w_u32(0x800347B8u, skip);
    if (!skip) draft_indirect_call(r_u32(0x80034740u), a0);
    callback_mode = r_u32(0x800347B8u);
    callback = r_u32(0x8003473Cu);
    output = draft_indirect_call(callback, a0, callback_mode);
    output = sub_8002454C(a0, output & 255u);
    if (output != 90u && output && (sint32)output >= 0) return 0xFFFFFFFCu;
    return output;
}

uint32 sub_80023D74(void)
{
    uint32 port = r_u32(0x800347ACu), current;
    if (r_u16(port + 10u) & 2u) { w_u16(port + 10u, 0u); return 0u; }
    w_u32(0x800347A4u, 1u);
    if (r_u32(0x80034784u) && (sint32)r_u32(0x800D0A9Cu) < 150)
        w_u32(0x800D0A9Cu, r_u32(0x800D0A9Cu) + 1u);
    if (!r_u32(0x80034788u) && (sint32)r_u32(0x800D0AA0u) < 150)
        w_u32(0x800D0AA0u, r_u32(0x800D0AA0u) + 1u);
    if (r_u32(0x8003476Cu) && (sint32)r_u32(0x80034788u) >= (sint32)r_u32(0x80034784u))
    {
        current = r_u32(0x80034784u);
        w_u32(0x80034778u, 0u); w_u32(0x80034774u, current);
        if (!sub_80023F04(r_u32(0x80034768u) + 240u * current))
            draft_indirect_call(r_u32(0x80034734u), 0xFFFFu);
        w_u32(0x8003477Cu, 0u);
        while ((sint32)r_u32(0x80034788u) >= (sint32)r_u32(0x80034774u))
            sub_80024238(r_u32(0x80034768u) + 240u * r_u32(0x80034774u));
        w_u16(r_u32(0x800347ACu) + 14u, 136u);
    }
    return 0u;
}


uint32 sub_8002454C(uint32 a0, uint32 a1)
{
    uint32 control = 136u, received, timer, elapsed, index, port;
    uint32 status_port, timer_base, timer_limit;
    if ((r_u8(r_u32(a0 + 60u)) >> 4) == 8u && r_u8(a0 + 68u) >= 9u) control = 34u;
    port = r_u32(0x800347ACu);
    while (!(r_u16(port + 4u) & 2u)) {}
    sub_800251D8(400u);
    port = r_u32(0x800347ACu);
    received = r_u8(port);
    w_u16(port + 14u, (uint16)((!r_u8(a0 + 68u) && (received >> 4) == 8u) ? 34u : control));
    status_port = r_u32(0x800347A8u);
    if (!(r_u32(status_port) & 128u))
    {
        timer_base = r_u32(0x800D0A90u);
        timer_limit = r_u32(0x800D0A94u);
        do
        {
            r_u16(0x1F801124u);
            timer = r_u16(0x1F801120u);
            if ((sint32)timer < (sint32)timer_base)
            {
                if (r_u16(0x1F801128u)) timer += r_u16(0x1F801128u);
                else timer += 0x10000u;
            }
            index = r_u16(0x1F801124u);
            elapsed = timer - timer_base;
            if (!(index & 512u)) elapsed = (uint32)((sint32)elapsed >> 3);
            if ((sint32)elapsed >= (sint32)timer_limit) return 0xFFFFFFFEu;
        } while (!(r_u32(status_port) & 128u));
    }
    if (r_u8(a0 + 232u) != 8u && r_u32(0x80034778u) == 2u)
    {
        sub_800251D8(60u);
        while (!sub_800251F8()) {}
    }
    w_u8(r_u32(0x800347ACu), (uint8)a1);
    if (r_u32(0x80034778u) == 3u && received == 128u)
    {
        port = r_u32(0x800347ACu);
        w_u32(r_u32(0x800347A8u), 0xFFFFFF7Fu);
        w_u16(port + 10u, r_u16(port + 10u) | 16u);
    }
    timer = r_u8(a0 + 69u);
    index = r_u8(a0 + 68u);
    w_u8(a0 + 69u, (uint8)(timer + 1u));
    if (index != 255u) w_u8(r_u32(a0 + 60u) + r_u8(a0 + 68u), (uint8)received);
    w_u8(a0 + 68u, (uint8)(r_u8(a0 + 68u) + 1u));
    return received;
}

void sub_8001FF08(uint32 vblank_counter)
{
    FUNCTION_MARKER(0x8001FF08, "SLUS_009.74");
    spu_sequence_start_timer(vblank_counter);
}

uint32 filename_path_refs_native(uint32 resident_profile, XportMemoryRef destination, uint32 capacity, uint32 filename, uint32 cdrom_prefix)
{
    uint32 source = filename, output;
    uint8 byte;
    uint32 empty = resident_profile ? 0x80035D20 : 0x80039DD0;
    uint32 root = resident_profile ? 0x80035D2C : 0x80039DD4;
    uint32 diagnostic = resident_profile ? 0x80035D30 : 0x80039DD8;
    uint32 suffix = resident_profile ? 0x80035D6C : 0x80039E14;
    char *path = (char *)destination.host_pointer;
    if (destination.kind == XPORT_MEMORY_REF_GUEST) {
        strcpy_guest(destination.guest_address, empty);
        if (cdrom_prefix) strcat_guest(destination.guest_address, 0x80035D24);
        if (r_u8(filename) != 0x5C) strcat_guest(destination.guest_address, root);
        output = strlen_guest(destination.guest_address);
    } else {
        if (destination.kind != XPORT_MEMORY_REF_HOST || !path || !capacity)
            draft_fail_fast("Invalid native filename path output", filename);
        output = 0;
        path[0] = 0;
        if (cdrom_prefix) {
            if (capacity < 7) draft_fail_fast("Native filename path exceeds capacity", filename);
            memcpy(path, "cdrom:", 7); output = 6;
        }
        if (r_u8(filename) != 0x5C) {
            if (capacity - output < 2) draft_fail_fast("Native filename path exceeds capacity", filename);
            path[output++] = '\\'; path[output] = 0;
        }
    }
    byte = r_u8(source);
    while (byte) {
        if (destination.kind == XPORT_MEMORY_REF_GUEST)
            w_u8(destination.guest_address + output, byte < 0x61 ? byte : (uint8)(byte - 0x20));
        else {
            if (output >= capacity) draft_fail_fast("Native filename path exceeds capacity", filename);
            path[output] = byte < 0x61 ? byte : (uint8)(byte - 0x20);
        }
        ++source; ++output;
        if ((sint32)(source - filename) >= 126)
            printf_guest_string_integer_guest(diagnostic, 60, filename, 128);
        byte = r_u8(source);
    }
    if (destination.kind == XPORT_MEMORY_REF_GUEST) {
        w_u8(destination.guest_address + output, 0);
        strcat_guest(destination.guest_address, suffix);
    } else {
        if (output >= capacity) draft_fail_fast("Native filename path exceeds capacity", filename);
        path[output] = 0;
        if (capacity - output < 3) draft_fail_fast("Native filename path exceeds capacity", filename);
        memcpy(path + output, ";1", 3);
    }
    return output + 3;
}

uint32 sub_800362E8(uint32 destination, uint32 filename, uint32 cdrom_prefix)
{
    FUNCTION_MARKER(0x800362E8, "SLUS_009.74");
    filename_path_refs_native(1, xport_guest_ref(destination), 0, filename, cdrom_prefix);
    return destination;
}

uint32 sub_800363FC(uint32 filename, uint32 *size_out, uint32 destination)
{
    uint32 size, result;
    FUNCTION_MARKER(0x800363FC, "SLUS_009.74");
    result = read_asset(filename, destination, &size);
    if (size_out) *size_out = size;
    return result;
}

uint32 sub_800374EC(uint32 result, uint32 filename)
{
    FUNCTION_MARKER(0x800374EC, "SLUS_009.74");
    return native_find_asset(result, filename);
}

uint32 sub_80029530(uint32 a0, uint32 a1, uint32 a2, uint32 a3)
{
    uint32 sizes[256];
    uint32 index = 16u, i, count, program, table, sample_table, active = 0u;
    uint32 capacity = 64u, total = 0u, aligned, allocated, accumulated, signature;
    sint32 requested = (sint32)(sint16)(a1 & 0xFFFFu);
    if (sub_80029448() == 1u) return 0xFFFFFFFFu;
    sub_80029420(1u);
    if (requested >= 16) goto no_slot;
    if (requested == -1)
    {
        for (i = 0u; i < 16u && r_u8(0x800D15C0u + i); ++i) {}
        if (i >= 16u) goto no_slot;
        index = i;
    }
    else
    {
        if (r_u8(0x800D15C0u + (uint32)requested)) goto no_slot;
        index = a1;
    }
    index = (uint32)(sint32)(sint16)(index & 0xFFFFu);
    w_u8(0x800D15C0u + index, 1u);
    w_u16(0x800D15D4u, (uint16)(r_u16(0x800D15D4u) + 1u));
    w_u32(0x800D14CCu + (index << 2), a0);
    signature = r_u32(a0);
    w_u32(0x800D15D8u, 0u);
    if ((signature >> 8) != 0x564142u) goto invalid_bank;
    if ((signature & 255u) == 112u && (sint32)r_u32(a0 + 4u) >= 5) capacity = 128u;
    w_u16(0x800D166Cu, (uint16)capacity);
    if (capacity < r_u16(a0 + 18u)) goto invalid_bank;
    program = a0 + 32u;
    w_u32(0x800D154Cu + (index << 2), program);
    table = program + (capacity << 4);
    for (i = 0u; i < capacity; ++i)
    {
        uint32 entry = program + (i << 4);
        count = r_u8(entry);
        w_u32(entry + 8u, active);
        if (count) ++active;
    }
    w_u32(0x800D150Cu + (index << 2), table);
    count = r_u8(a0 + 22u);
    sample_table = table + ((uint32)r_u16(a0 + 18u) << 9);
    for (i = 0u; i < 256u; ++i)
    {
        if (count >= i)
        {
            sizes[i] = (uint32)r_u16(sample_table) << ((sint32)r_u32(a0 + 4u) >= 5 ? 3u : 2u);
            total += sizes[i];
        }
        sample_table += 2u;
    }
    aligned = (total + 63u) & 0xFFFFFFC0u;
    /* todo: bind native VAB ownership; callback receives size, allocation argument, bank and sample-table end */
    allocated = draft_indirect_call(a2, aligned, a3, index, sample_table);
    if (allocated == 0xFFFFFFFFu) return 0xFFFFFFFFu;
    if (allocated + aligned > 0x80000u) goto invalid_bank;
    w_u32(0x800D161Cu + (index << 2), allocated);
    accumulated = 0u;
    for (i = 0u; i <= count; ++i)
    {
        accumulated += sizes[i];
        w_u16(program + ((i >> 1) << 4) + ((i & 1u) ? 14u : 12u),
            (uint16)((allocated + accumulated) >> 3));
    }
    w_u32(0x800D15DCu + (index << 2), accumulated);
    w_u8(0x800D15C0u + index, 2u);
    return index;
invalid_bank:
    w_u8(0x800D15C0u + index, 0u);
    sub_80029420(0u);
    w_u16(0x800D15D4u, (uint16)(r_u16(0x800D15D4u) - 1u));
    return 0xFFFFFFFFu;
no_slot:
    sub_80029420(0u);
    return 0xFFFFFFFFu;
}

uint32 draft_cd_timeout(void)
{
    uint32 now = draft_missing_call(0x80015DB8u, 0xFFFFFFFFu);
    uint32 iterations, sync, ready, label, ready_name, command, command_name, sync_name;
    if ((sint32)r_u32(0x800D0D3Cu) >= (sint32)now)
    {
        iterations = r_u32(0x800D0D40u);
        w_u32(0x800D0D40u, iterations + 1u);
        if ((sint32)iterations <= 3932160) return 0u;
    }
    draft_missing_call(0x800224B0u, 0x80015178u);
    sync = r_u8(0x80035320u);
    ready = r_u8(0x80035321u);
    label = r_u32(0x800D0D44u);
    ready_name = r_u32(0x800350E8u + 4u * ready);
    command = r_u8(0x80035061u);
    command_name = r_u32(0x80035068u + 4u * command);
    sync_name = r_u32(0x800350E8u + 4u * sync);
    /* Keep the fifth printf argument originally passed on the stack */
    draft_missing_call(0x80015B28u, 0x80015188u, label, command_name, sync_name, ready_name);
    sub_80027A18();
    return 0xFFFFFFFFu;
}

void draft_cd_dispatch(uint32 site)
{
    uint32 port, saved_bank, flags, callback;
    if (!sub_8001CB9C()) return;
    port = r_u32(0x80035308u);
    saved_bank = r_u8(port) & 3u;
    for (;;)
    {
        flags = sub_80026AD8();
        if (!flags) break;
        if (flags & 4u)
        {
            callback = r_u32(0x80035048u);
            if (callback) draft_indirect_call(callback, r_u8(0x80035321u), 0x800D0D2Cu);
        }
        if (flags & 2u)
        {
            callback = r_u32(0x80035044u);
            if (callback) draft_indirect_call(callback, r_u8(0x80035320u), 0x800D0D24u);
        }
    }
    w_u8(r_u32(0x80035308u), (uint8)saved_bank);
}

uint32 sub_8002703C(uint32 mode, uint32 result)
{
    uint8 response[8];
    sint32 completion;
    uint32 index;
    FUNCTION_MARKER(0x8002703C, "SLUS_009.74");
    /* use the existing CD owner; private polling and controller timing are retired */
    completion = CdSync((sint32)mode, result ? response : NULL);
    if (result && (completion == 2 || completion == 5))
    {
        if (!psx_addr(result, sizeof(response)))
            draft_fail_fast("Invalid CD sync result span", result);
        for (index = 0; index < 8; ++index)
            w_u8(result + index, response[index]);
    }
    return completion;
}

uint32 sub_800272BC(uint32 a0, uint32 a1)
{
    uint32 result, source, i;
    w_u32(0x800D0D3Cu, draft_missing_call(0x80015DB8u, 0xFFFFFFFFu) + 960u);
    w_u32(0x800D0D40u, 0u);
    w_u32(0x800D0D44u, 0x80015208u);
    do
    {
        if (draft_cd_timeout()) return 0xFFFFFFFFu;
        draft_cd_dispatch(0x80027424u);
        result = r_u8(0x80035322u);
        if (result)
        {
            w_u8(0x80035322u, 0u);
            source = 0x800D0D34u;
        }
        else
        {
            result = r_u8(0x80035321u);
            if (!result) continue;
            w_u8(0x80035321u, 0u);
            source = 0x800D0D2Cu;
        }
        if (a1) for (i = 0u; i < 8u; ++i) w_u8(a1 + i, r_u8(source + i));
        return result;
    } while (!a0);
    return 0u;
}
