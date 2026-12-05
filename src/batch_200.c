#include "batch.h"

uint32 level_sub_80079D10(uint32 owner, uint32 unused, uint32 reason)
{
    uint32 flags;
    uint32 state;
    uint32 source;
    uint32 source_state;
    uint32 model;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 group;
    uint32 word;
    uint32 offset;
    uint32 address;
    uint32 high;
    uint32 low;
    uint32 shift;
    uint32 previous;
    uint32 words[2];
    uint32 selection;
    uint32 random;
    uint32 product;
    uint32 owner_flags;

    FUNCTION_MARKER(0x80079D10, "LEVEL.BIN");

    flags = r_u32(owner + 0x38);
    state = r_u32(owner + 0x388);
    if ((flags & 0x4000) == 0)
        return 0;
    source = r_u32(0x8009D638);
    source_state = r_u32(source + 0x388);
    w_u32(owner + 0x36C, 0x80079A50);
    w_u32(owner + 0x374, 0);
    w_u32(owner + 0x378, 0);
    w_u32(owner + 0x37C, 0);
    model = r_u32(source + 0x100);
    if (model == 0 || r_u32(model + 0x74) == 0) {
        sub_8004F748(1, 0x32, 0xF, 0x78, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0);
    } else {
        flags = r_u32(owner + 0x38);
        w_u32(owner + 0x38, flags & 0xFFFFBFFF);
        level_sub_8003F454(owner, 0xF, 0, 0);
        w_u32(source_state + 0x9C, 0x800);
        w_u32(source_state + 0x10, 3);
        w_u32(owner + 0x228, 0);
        w_u32(owner + 0x230, 0);
        w_u32(source + 0xC, 0x102A);
        w_u32(source + 0x10, 0x200);
        w_u32(source + 0x37C, 0x800476C4);
        w_u32(source + 0x14, 0x08000400);
        w_u32(source + 0x378, 0x800476E8);
        first = r_u32(owner + 0x284);
        w_u32(source + 0x284, first);
        first = r_u32(owner + 0x20C);
        second = r_u32(owner + 0x210);
        third = r_u32(owner + 0x214);
        w_u32(source + 0x20C, first);
        w_u32(source + 0x210, second);
        w_u32(source + 0x214, third);
        first = r_u32(owner + 0x228);
        second = r_u32(owner + 0x22C);
        third = r_u32(owner + 0x230);
        w_u32(source + 0x228, first);
        w_u32(source + 0x22C, second);
        w_u32(source + 0x230, third);
        first = r_u32(owner + 0x258);
        second = r_u32(owner + 0x25C);
        third = r_u32(owner + 0x260);
        w_u32(source + 0x258, first);
        w_u32(source + 0x25C, second);
        w_u32(source + 0x260, third);
        first = r_u32(owner + 0x264);
        second = r_u32(owner + 0x268);
        third = r_u32(owner + 0x26C);
        w_u32(source + 0x264, first);
        w_u32(source + 0x268, second);
        w_u32(source + 0x26C, third);
        first = r_u32(owner + 0x270);
        second = r_u32(owner + 0x274);
        third = r_u32(owner + 0x278);
        w_u32(source + 0x270, first);
        w_u32(source + 0x274, second);
        w_u32(source + 0x278, third);
        for (group = 0; group < 2; ++group) {
            offset = 0x2D8 + group * 8;
            for (word = 0; word < 2; ++word) {
                address = owner + offset + word * 4;
                high = r_u32((address + 3) & 0xFFFFFFFC);
                low = r_u32(address & 0xFFFFFFFC);
                shift = (address & 3) * 8;
                words[word] = shift != 0 ? (low >> shift) | (high << (32 - shift)) : low;
            }
            for (word = 0; word < 2; ++word) {
                address = source + offset + word * 4;
                shift = (address & 3) * 8;
                if (shift == 0) {
                    w_u32(address, words[word]);
                    w_u32(address, words[word]);
                } else {
                    high = (address + 3) & 0xFFFFFFFC;
                    previous = r_u32(high);
                    w_u32(high, (previous & (0xFFFFFFFFu << shift)) | (words[word] >> (32 - shift)));
                    low = address & 0xFFFFFFFC;
                    previous = r_u32(low);
                    w_u32(low, (previous & (0xFFFFFFFFu >> (32 - shift))) | (words[word] << shift));
                }
            }
        }
        first = r_u16(owner + 0x2E8);
        w_u16(source + 0x2E8, first);
        first = r_u16(owner + 0x2EC);
        w_u16(source + 0x2EC, first);
        first = r_u32(owner + 0x2D4);
        w_u32(source + 0x2D4, first);
        first = r_u16(owner + 0x3C8);
        w_u16(source + 0x3C8, first);
        first = r_u32(owner + 0x208);
        w_u32(source + 0x208, first);
        flags = r_u32(state);
        selection = 0x1E;
        if ((flags & 2) == 0) {
            selection = 0x14;
            if (reason == 0x31) {
                w_u32(source_state + 0x10, 3);
            } else {
                random = sub_8001552C();
                product = random * 100;
                if ((uint32)((sint32)product >> 15) < 0x32) {
                    random = sub_8001552C();
                    product = random * 3;
                    selection = ((sint32)product >> 15) + 10;
                } else {
                    random = sub_8001552C();
                    product = random * 3;
                    selection = (sint32)product >> 15;
                }
            }
        }
        w_u32(source + 0x54, selection);
        flags = r_u32(owner + 0xC);
        owner_flags = r_u32(owner + 0x10);
        w_u32(owner + 0xC, (flags & 0xFFFFFFD7) | 0x20000);
        w_u32(owner + 0x10, owner_flags | 0x13);
    }
    flags = r_u32(state);
    w_u32(state, flags & 0xFFDFBE9F);
    flags = r_u32(owner + 0xC);
    w_u32(owner + 0xC, flags | 0x20);
    flags = r_u32(owner + 0x10);
    w_u32(owner + 0x10, flags & 0xFFFFFFEF);
    return 1;
}
