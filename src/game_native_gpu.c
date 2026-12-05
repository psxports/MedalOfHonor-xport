#include "batch.h"
#include "game_draft_signatures.h"
#include "game_shell_signatures.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_gpu.h"

/* Native PsyQ adapters for the shell frame submission */
uint32 native_draw_sync(uint32 mode)
{
    return (uint32)DrawSync((sint32)mode);
}

uint32 native_put_draw_env(uint32 guest_environment)
{
    return sub_80017348(guest_environment);
}

uint32 native_put_disp_env(uint32 guest_environment)
{
#if defined(AP_WEB)
    native_music_frame();
#endif
    return sub_80017408(guest_environment);
}

uint32 native_put_scanout_disp_env(uint32 guest_environment)
{
    GpuDisplayTiming timing;
    PSX_RECT visible;
    uint32 result = native_put_disp_env(guest_environment);
    /* both viewports share the accepted full display range */
    if (gpu_get_display_timing(&timing) && gpu_get_scanout_rect(&visible)) {
        sint32 rows = timing.vertical_end - timing.vertical_start;
        if (timing.mode & 4) rows *= 2;
        gpu_set_display(r_s16(guest_environment), r_s16(guest_environment + 2), visible.w, rows);
    }
    return result;
}

uint32 native_draw_otag(uint32 guest_ordering_table)
{
    /* RAM pointers retain guest addresses in the linked packet tags */
    DrawOTag((uint32 *)draft_guest_pointer(guest_ordering_table, sizeof(uint32)));
    /* TODO Original queue result is unspecified to the shell caller */
    return 0u;
}

uint32 shell_sub_8004B894(uint32 screen)
{
    uint32 animation, resource;
    FUNCTION_MARKER(0x8004B894u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    animation = r_u32(screen + 52u);
    if (!animation) return 2u;
    do
    {
        resource = r_u32(animation + 100u);
        if (resource)
        {
            if (shell_sub_8003D890(resource) < 0) return (uint32)-4;
            w_u32(animation + 100u, 0u);
        }
        resource = r_u32(animation + 104u);
        if (resource)
        {
            if (shell_sub_8003D890(resource) < 0) return (uint32)-4;
            w_u32(animation + 104u, 0u);
        }
        resource = r_u32(animation + 92u);
        if (resource)
        {
            if ((sint32)draft_missing_call(0x80053358u, resource) < 0) return (uint32)-4;
            w_u32(animation + 92u, 0u);
        }
        resource = r_u32(animation + 96u);
        if (resource)
        {
            if ((sint32)draft_missing_call(0x80053358u, resource) < 0) return (uint32)-4;
            w_u32(animation + 96u, 0u);
        }
        animation = r_u32(animation + 136u);
    } while (animation);
    return 0u;
}

static void brief_input_sound(uint32 data, uint32 sample)
{
    uint32 bank = r_u32(data), voice, table, left, right, rate, variation;
    sint32 bank_id;
    if (!bank)
    {
        w_u32(0x8007C218u, (uint32)-2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 12u);
    w_u32(0x8007C374u, voice);
    w_u32(table + sample * 4u, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 16u);
    right = r_u8(bank + 17u);
    rate = r_u32(bank + 4u);
    variation = r_u32(bank + 8u);
    shell_sub_80063510(bank_id, (sint32)sample, voice, left, right, rate, variation);
}

void shell_sub_8003FA7C(uint32 screen)
{
    FUNCTION_MARKER(0x8003FA7Cu, "SHELL.BIN");
    shell_sub_8004E1B8(r_u32(screen + 80u), 0u);
}

uint32 shell_sub_8003FAA0(uint32 screen)
{
    uint32 data;
    FUNCTION_MARKER(0x8003FAA0u, "SHELL.BIN");
    data = r_u32(screen + 80u);
    if (!r_u8(0x8007BA88u)) return 0u;
    if (shell_sub_8005F258(6u) & 255u)
    {
        if (r_u32(r_u32(screen + 28u) + 176u))
        {
            brief_input_sound(data, 5u);
            return 5u;
        }
        brief_input_sound(data, 7u);
        return 6u;
    }
    if (shell_sub_8005F258(12u) & 255u)
    {
        brief_input_sound(data, 6u);
        return 2u;
    }
    if (shell_sub_8005F258(7u) & 255u)
    {
        brief_input_sound(data, 5u);
        return 3u;
    }
    if ((shell_sub_8005F258(2u) & 255u) || (shell_sub_8005F258(14u) & 255u)) return 5u;
    if ((shell_sub_8005F258(3u) & 255u) || (shell_sub_8005F258(15u) & 255u)) return 4u;
    return 0u;
}

void shell_sub_8004CDEC(uint32 group)
{
    uint32 image;
    FUNCTION_MARKER(0x8004CDECu, "SHELL.BIN");
    if (!group || group != r_u32(r_u32(group + 184u) + 28u)) return;
    image = r_u32(group + 112u);
    if (image) shell_sub_8004CFB4(image, 1u);
    for (image = r_u32(group + 120u); image; image = r_u32(image + 208u))
        shell_sub_8004CFB4(image, 1u);
}

uint32 shell_sub_80063070(uint32 bank)
{
    sint32 identifier;
    FUNCTION_MARKER(0x80063070, "SHELL.BIN");
    if (!bank) return -2;
    identifier = r_s16(bank);
    w_u8(0x8007C21C + identifier, 1);
    identifier = r_s16(bank);
    draft_missing_call(0x80020418, (uint32)identifier);
    shell_sub_80045328(bank);
    return 0;
}

void shell_sub_800630CC(void)
{
    uint32 index, allocation;
    FUNCTION_MARKER(0x800630CC, "SHELL.BIN");
    for (index = 0; index < 16; ++index) {
        allocation = r_u32(0x8007C2C4 + index * 4);
        if (allocation) shell_sub_80045328(allocation);
    }
}

void shell_sub_80063124(void)
{
    FUNCTION_MARKER(0x80063124u, "SHELL.BIN");
    draft_missing_call(0x800201F8u);
    draft_missing_call(0x8001FC78u, 0u);
    draft_missing_call(0x8001F70Cu, 0u, 0u);
    draft_missing_call(0x800156DCu, 0x66FFFu);
    draft_missing_call(0x80020268u, 0x19000u);
    draft_missing_call(0x80015DB8u, 10u);
    draft_missing_call(0x800204C8u);
    draft_missing_call(0x8001D160u);
}









uint32 native_draw_sync_callback(uint32 callback)
{
    return sub_80016D40(callback);
}
