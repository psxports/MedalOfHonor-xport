#include "batch.h"
#include "xport_trace.h"

/* full sixty-two-word LEVEL MIPS and complete Ghidra; paired loads erase entry register residue */
void sub_800539C8(uint32 owner, uint32 instance, uint32 source)
{
    uint32 index, group, pointer, address, shift, lane, high, low, words[2], value;
    FUNCTION_MARKER(0x800539C8, "LEVEL.BIN");
    if (source) {
        for (index = 0; index < 6; ++index) {
            address = source + (index < 3 ? 0x20C + index * 4 : 0x228 + (index - 3) * 4);
            value = (r_u32(address) + 1) >> 1;
            w_u16(owner + 0x3A4 + (index % 3) * 2, value);
        }
        return;
    }
    if (!instance) return;
    for (group = 0; group < 2; ++group) {
        pointer = r_u32(instance + 4);
        for (index = 0; index < 2; ++index) {
            address = pointer + 0x10 + group * 8 + index * 4;
            lane = address & 3; shift = lane * 8;
            if (shift) {
                high = r_masked_u32((address + 3) & 0xFFFFFFFC, (1U << lane) - 1);
                low = r_masked_u32(address & 0xFFFFFFFC, (15U << lane) & 15);
                words[index] = (high << (32 - shift)) | (low >> shift);
            } else {
                high = r_masked_u32(address, 15);
                low = r_masked_u32(address, 15);
                words[index] = low;
            }
        }
        for (index = 0; index < 2; ++index) {
            address = owner + 0x3A4 + group * 8 + index * 4;
            lane = address & 3; shift = lane * 8; value = words[index];
            if (shift) {
                w_masked_u32((address + 3) & 0xFFFFFFFC, value >> (32 - shift), (1U << lane) - 1);
                w_masked_u32(address & 0xFFFFFFFC, value << shift, (15U << lane) & 15);
            } else {
                w_masked_u32(address, value, 15);
                w_masked_u32(address, value, 15);
            }
        }
    }
    sub_8006D788(owner);
}
