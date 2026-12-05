#include "batch.h"

static void calibration_poll_sound(uint32 data, sint32 sample)
{
    uint32 bank, voice, table, left, right, rate, variation;
    sint32 bank_id;
    bank = r_u32(data);
    if (!bank) {
        w_u32(0x8007C218u, (uint32)-2);
        return;
    }
    voice = shell_sub_8006349C();
    table = r_u32(bank + 0x0Cu);
    w_u32(0x8007C374u, voice);
    w_u32(table + (uint32)sample * 4u, voice);
    bank_id = r_s16(bank);
    left = r_u8(bank + 0x10u);
    right = r_u8(bank + 0x11u);
    rate = r_u32(bank + 4u);
    variation = r_u32(bank + 8u);
    shell_sub_80063510(bank_id, sample, voice, left, right, rate, variation);
}

static void calibration_poll_advance(uint32 screen)
{
    uint32 group, disabled, attempt, output;
    sint32 count;
    if (!screen || !r_u32(screen + 0x20u)) return;
    count = r_s32(screen + 0x28u);
    group = r_u32(screen + 0x1Cu);
    if (count <= 0) return;
    attempt = 0u;
    for (;;) {
        group = r_u32(group + 0xB4u);
        if (!group) group = r_u32(screen + 0x20u);
        disabled = r_u8(group + 0x51u);
        ++attempt;
        if (!disabled) {
            output = r_u32(screen + 0x2Cu);
            w_u32(screen + 0x1Cu, group);
            if (output) w_u32(output, r_u32(group + 0x38u));
            return;
        }
        if ((sint32)attempt >= r_s32(screen + 0x28u)) return;
    }
}

uint32 sub_800410BC(uint32 screen)
{
    uint32 data, button_offset, axis;
    FUNCTION_MARKER(0x800410BCu, "SHELL.BIN");

    data = r_u32(screen + 0x50u);
    if (r_s32(data + 0x10u) > 0) return 0u;
    if (r_s32(data + 0x18u) > 0) return 0u;
    if (!r_u8(0x8007BA88u)) return 0u;
    button_offset = r_u32(0x8007A258u) ? 8u : 0u;

    if ((shell_sub_8005F258(24u + button_offset) & 255u) ||
        (shell_sub_8005F258(22u + button_offset) & 255u)) {
        if (r_u32(0x8007A25Cu)) return 5u;
        calibration_poll_sound(data, 6);
        return 5u;
    }
    if (shell_sub_8005F258(23u + button_offset) & 255u) {
        calibration_poll_sound(data, 7);
        if (!r_u32(0x8007A25Cu)) return 2u;
        axis = r_u32(0x8007A260u);
        shell_sub_80040D10();
        shell_sub_80040DB0(screen, 3);
        sub_80040EC0(screen, 0u);
        if (axis == 1u) calibration_poll_advance(screen);
        return 0u;
    }
    if ((shell_sub_8005F258(25u + button_offset) & 255u) &&
        r_u32(0x8007A25Cu) == 1u) {
        calibration_poll_sound(data, 7);
        return 6u;
    }
    if (r_u32(0x8007A25Cu)) return 0u;
    if ((shell_sub_8005F258(18u + button_offset) & 255u) ||
        (shell_sub_8005F258(20u + button_offset) & 255u)) {
        calibration_poll_sound(data, 5);
        return 3u;
    }
    if ((shell_sub_8005F258(19u + button_offset) & 255u) ||
        (shell_sub_8005F258(21u + button_offset) & 255u)) {
        calibration_poll_sound(data, 5);
        return 4u;
    }
    return 0u;
}

