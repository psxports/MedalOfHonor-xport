#include "batch.h"

/* shell input transitions, original mips and full ghidra reviewed */
static void input_changed(uint32 event, uint32 old_value, uint32 value)
{
    uint32 counter, latch;
    if (old_value == value) return;
    counter = r_u32(0x80039C68);
    latch = r_u8(event + 2);
    latch = latch == 0;
    w_u32(0x80039C68, counter + 1);
    w_u8(event + 2, latch);
    if (latch == 0) w_u8(event + 3, 0);
}

static void input_packet(uint32 player)
{
    uint32 packet = 0x8007BDF8 + player * 0x28;
    uint32 mask_address = 0x8007BDF0 + player * 4;
    uint32 mode_address = 0x8007BE48 + player * 4;
    uint32 axes = 0x8007BCC8 + player * 4;
    uint32 upper, lower;
    if (r_u8(packet) == 0) {
        upper = r_u8(packet + 2);
        lower = r_u8(packet + 3);
        w_u32(mask_address, ~((upper << 8) | lower));
        shell_sub_8005F3A4(player);
        w_u8(axes, r_u8(packet + 6));
        w_u8(axes + 1, r_u8(packet + 7));
        w_u8(axes + 2, r_u8(packet + 4));
        w_u8(axes + 3, r_u8(packet + 5));
    } else {
        w_u32(mask_address, 0);
        w_u32(mode_address, 3);
    }
}

static void input_bit(uint32 event, uint32 mask_address, uint32 shift)
{
    uint32 raw = r_u32(mask_address);
    uint32 old_value = r_u8(event);
    uint32 value = (raw >> shift) & 1;
    w_u8(event + 1, old_value);
    w_u8(event, value);
    input_changed(event, old_value, value);
}

static uint32 input_axis_value(uint32 raw, uint32 mode_address, uint32 axis_address, uint32 high)
{
    if (raw == 0 || r_u32(mode_address) - 1 >= 2) return 0;
    if (high != 0) return r_u8(axis_address) >= 247;
    return r_u8(axis_address) < 9;
}

static void input_axis_event(uint32 event, uint32 mask_address, uint32 mode_address,
    uint32 axis_address, uint32 high, uint32 shared)
{
    uint32 old_value = r_u8(event);
    uint32 raw = r_u32(mask_address);
    uint32 value, previous;
    w_u8(event + 1, old_value);
    value = input_axis_value(raw, mode_address, axis_address, high);
    if (shared != 0 && value == 0) {
        raw = r_u32(mask_address + 4);
        value = input_axis_value(raw, mode_address + 4, axis_address + 4, high);
    }
    previous = r_u8(event + 1);
    w_u8(event, value);
    input_changed(event, previous, value);
}

static void input_shared_bit(uint32 event, uint32 mask)
{
    uint32 old_value = r_u8(event);
    uint32 raw, value, current, previous;
    w_u8(event + 1, old_value);
    if (mask == 1) raw = r_u8(0x8007BDF0);
    else raw = r_u32(0x8007BDF0);
    value = (raw & mask) != 0;
    if (value == 0) {
        if (mask == 1) raw = r_u8(0x8007BDF4);
        else raw = r_u32(0x8007BDF4);
        value = (raw & mask) != 0;
    }
    w_u8(event, value);
    current = r_u8(event);
    previous = r_u8(event + 1);
    input_changed(event, previous, current);
}

void sub_8005D590(void)
{
    static const uint32 masks[14] = {
        0x1000, 0x4000, 0x8000, 0x2000, 4, 1, 0x10,
        0x40, 0x80, 0x20, 8, 2, 0x800, 0x100
    };
    uint32 player, event, mask_address, mode_address, axes, index;
    FUNCTION_MARKER(0x8005D590, "SHELL.BIN");
    input_packet(0);
    input_packet(1);
    for (player = 0; player < 2; ++player) {
        event = 0x8007BD24 + player * 0xA8;
        mask_address = 0x8007BDF0 + player * 4;
        mode_address = 0x8007BE48 + player * 4;
        axes = 0x8007BCC8 + player * 4;
        input_bit(event, mask_address, 15);
        input_bit(event + 4, mask_address, 13);
        input_axis_event(event + 8, mask_address, mode_address, axes, 0, 0);
        input_axis_event(event + 12, mask_address, mode_address, axes, 1, 0);
        input_bit(event + 16, mask_address, 6);
        input_bit(event + 20, mask_address, 4);
        input_bit(event + 24, mask_address, 11);
        input_bit(event + 28, mask_address, 8);
    }
    for (index = 0; index < 14; ++index) {
        input_shared_bit(0x8007BCDC + index * 4, masks[index]);
        input_shared_bit(0x8007BD64 + index * 4, masks[index]);
    }
    for (index = 0; index < 4; ++index) {
        axes = 0x8007BCC8 + (index >> 1);
        input_axis_event(0x8007BD14 + index * 4, 0x8007BDF0, 0x8007BE48,
            axes, index & 1, 1);
        input_axis_event(0x8007BD9C + index * 4, 0x8007BDF0, 0x8007BE48,
            axes, index & 1, 1);
    }
}
