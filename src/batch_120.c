#include "batch.h"

static void calibration_advance(uint32 screen, uint32 endpoint, uint32 link)
{
    uint32 group, output, disabled, attempt;
    sint32 count;
    if (!screen || !r_u32(screen + endpoint)) return;
    count = r_s32(screen + 0x28u);
    group = r_u32(screen + 0x1Cu);
    if (count <= 0) return;
    attempt = 0u;
    for (;;) {
        group = r_u32(group + link);
        if (!group) group = r_u32(screen + endpoint);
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

static void calibration_sound(uint32 data, sint32 sample)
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

void sub_80040100(uint32 screen, uint32 event)
{
    uint32 data, counter, group, selection, target, mode, player, pointer;
    uint32 output_x, output_y, x, y, accepted;
    FUNCTION_MARKER(0x80040100u, "SHELL.BIN");

    data = r_u32(screen + 0x50u);
    if (!r_u8(0x8007BB10u)) return;
    if (r_u32(0x8007BB14u) == 2u) {
        group = r_u32(screen + 0x1Cu);
        w_u8(screen + 0x75u, 1u);
        target = r_u32(group + 0x3Cu);
        w_u32(0x8007BA68u, target);
        return;
    }
    counter = r_u32(data + 0x18u);
    if ((sint32)counter > 0) {
        w_u32(data + 0x18u, counter - 1u);
        return;
    }
    if (r_s32(data + 0x10u) > 0) {
        shell_sub_80040E64(screen, 0u);
        w_u32(data + 0x10u, r_u32(data + 0x10u) - 1u);
        return;
    }
    shell_sub_80040DB0(screen, 3u);
    shell_sub_80040E64(screen, 1u);
    if (r_u8(data + 0x14u)) {
        w_u8(data + 0x14u, 0u);
        sub_80040EC0(screen, 0u);
        if (!r_u32(0x8007A260u))
            calibration_advance(screen, 0x20u, 0xB4u);
    }
    if (r_u8(0x8007A268u)) {
        shell_sub_80040DB0(screen, 3u);
        sub_80040EC0(screen, 0u);
        shell_sub_80040D10();
        shell_sub_8004DE14();
        return;
    }
    player = r_u32(0x8007A258u);
    if (r_u32(0x8007BE48u + player * 4u) != 1u) {
        w_u8(0x8007A268u, 1u);
        w_u32(data + 0x18u, 15u);
        return;
    }
    if (event == 2u) {
        shell_sub_8004DE14();
        return;
    }
    mode = r_u32(0x8007A25Cu);
    if (mode == 1u) {
        if (event == 6u) {
            shell_sub_80040DB0(screen, 3u);
            sub_80040EC0(screen, 1u);
            shell_sub_80040D10();
            return;
        }
        group = r_u32(screen + 0x1Cu);
        selection = r_u32(group + 0x38u);
        output_x = 0u;
        output_y = 0u;
        if (selection >= 2u && selection <= 6u) {
            pointer = r_u32(0x8007A264u);
            output_x = pointer + (selection - 2u) * 2u;
            output_y = output_x + 1u;
        } else {
            trap(8);
        }
        target = r_u32(0x8007A260u);
        sub_80040B78(screen, target, output_x, output_y);
    }
    if (event == 5u) {
        mode = r_u32(0x8007A25Cu);
        if (!mode) {
            group = r_u32(screen + 0x1Cu);
            selection = r_u32(group + 0x38u);
            if (selection == 0u) w_u32(0x8007A260u, 0u);
            else if (selection == 1u) w_u32(0x8007A260u, 1u);
            else trap(8);
            sub_80040EC0(screen, 1u);
            shell_sub_80040D10();
            return;
        }
        group = r_u32(screen + 0x1Cu);
        selection = r_u32(group + 0x38u);
        accepted = 0u;
        if (selection >= 2u && selection <= 6u) {
            pointer = r_u32(0x8007A264u);
            if (selection == 2u) {
                x = r_u8(pointer);
                if (x - 108u < 41u) {
                    y = r_u8(pointer + 1u);
                    accepted = y >= 108u && y < 149u;
                }
            } else if (selection == 3u) {
                if (r_u8(pointer + 2u) < 21u)
                    accepted = r_u8(pointer + 3u) < 21u;
            } else if (selection == 4u) {
                if (r_u8(pointer + 4u) >= 235u)
                    accepted = r_u8(pointer + 5u) < 21u;
            } else if (selection == 5u) {
                if (r_u8(pointer + 6u) >= 235u)
                    accepted = r_u8(pointer + 7u) >= 235u;
            } else {
                if (r_u8(pointer + 8u) < 21u)
                    accepted = r_u8(pointer + 9u) >= 235u;
            }
            if (!accepted) {
                calibration_sound(data, 7);
                shell_sub_80040DB0(screen, 3u);
                shell_sub_80040DB0(screen, 5u);
                w_u32(data + 0x10u, 60u);
            } else {
                calibration_sound(data, 6);
                if (selection == 6u) {
                    shell_sub_80040DB0(screen, 3u);
                    shell_sub_80040DB0(screen, 6u);
                    w_u32(data + 0x10u, 60u);
                    w_u8(data + 0x14u, 1u);
                } else {
                    calibration_advance(screen, 0x20u, 0xB4u);
                }
            }
        }
        return;
    }
    if (event == 3u) calibration_advance(screen, 0x24u, 0xB0u);
    if (event == 4u) calibration_advance(screen, 0x20u, 0xB4u);
}

