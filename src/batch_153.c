#include "batch.h"

void sub_800622D8(uint8 advance)
{
    uint32 flow, group, stage, count, record;
    FUNCTION_MARKER(0x800622D8, "SHELL.BIN");
    flow = r_u32(0x80039C58);
    if (flow == 4) return;
    if (r_u32(0x80039D1C) == 3) return;
    if (flow == 5 || (flow != 3 && flow != 0)) return;
    group = r_u32(0x80039C88);
    stage = r_u32(0x80039C84);
    count = r_u32(0x80038D98 + group * 12);
    if ((sint32)(stage + 1) >= (sint32)count) {
        record = r_u32(0x80038D90 + group * 12);
        w_u32(0x800387EC + record * 152, 1);
    }
    shell_sub_800625BC();
    sub_80062694();
    sub_800628A4();
    sub_8006294C();
    if (advance) sub_80062498();
    else {
        group = r_u32(0x80039C88);
        stage = r_u32(0x80039C84);
        count = r_u32(0x80038D98 + group * 12);
        ++stage;
        if ((sint32)stage >= (sint32)count) {
            stage = 0;
            group = group == 5 ? 7 : group + 1;
        }
        if ((sint32)group < 8) {
            record = r_u32(0x80038D90 + group * 12);
            w_u32(0x80038778 + stage * 36 + record * 152, 1);
        }
    }
    w_u32(0x80039C58, 5);
}

void sub_80062498(void)
{
    uint32 group, table, stage, count, record;
    FUNCTION_MARKER(0x80062498, "SHELL.BIN");
    group = r_u32(0x80038674);
    table = 0x80038D90 + group * 12;
    stage = r_u32(table + 4);
    w_u32(table + 4, stage + 1);
    group = r_u32(0x80038674);
    table = 0x80038D90 + group * 12;
    stage = r_u32(table + 4);
    count = r_u32(table + 8);
    if ((sint32)stage >= (sint32)count) {
        uint32 next_group = group + 1;
        w_u32(0x80038674, next_group);
        if (next_group == 6) w_u32(0x80038674, group + 2);
        group = r_u32(0x80038674);
        if ((sint32)group >= 8) {
            count = r_u32(0x80038DEC);
            w_u32(0x80038674, 7);
            w_u32(0x80038DE8, count - 1);
        } else {
            w_u32(0x80038D94 + group * 12, 0);
            stage = 0;
        }
    }
    group = r_u32(0x80038674);
    table = 0x80038D90 + group * 12;
    count = r_u32(table + 4);
    w_u32(0x80038678, count);
    record = r_u32(table);
    w_u32(0x80038778 + stage * 36 + record * 152, 1);
}

void shell_sub_800625BC(void)
{
    uint32 group, stage, count, record, destination, index;
    FUNCTION_MARKER(0x800625BC, "SHELL.BIN");
    group = r_u32(0x80039C88);
    stage = r_u32(0x80039C84);
    count = r_u32(0x80038D98 + group * 12);
    record = r_u32(0x80038D90 + group * 12);
    ++stage;
    if ((sint32)stage >= (sint32)count) return;
    destination = 0x80038758 + record * 152 + stage * 36;
    for (index = 0; index < 13; ++index) {
        uint16 value = r_u16(0x80038D5C + index * 4);
        w_u16(destination + index * 2, value);
    }
    w_u32(0x80038774 + record * 152 + stage * 36, r_u32(0x80038D54));
}

void sub_80062694(void)
{
    uint32 group, table, stage, record, destination, index;
    uint32 delta_18, total_10, delta_10, total_14, delta_14, total_18;
    uint32 total_1c, delta_1c, total_20, delta_20;
    uint32 total_24, delta_24, delta_28, delta_2c, total_28, total_2c;
    uint32 sum, value, total;
    sint16 current_score, previous_score;
    uint16 score_bits;
    FUNCTION_MARKER(0x80062694, "SHELL.BIN");
    group = r_u32(0x80039C88);
    delta_18 = r_u32(0x80039CB0);
    table = 0x80038D90 + group * 12;
    stage = r_u32(table + 4);
    total_10 = r_u32(0x800385DC);
    delta_10 = r_u32(0x80039CA8);
    record = r_u32(table);
    total_14 = r_u32(0x800385E0);
    w_u32(0x800385DC, total_10 + delta_10);
    delta_14 = r_u32(0x80039CAC);
    total_18 = r_u32(0x800385E4);
    w_u32(0x800385E4, total_18 + delta_18);
    w_u32(0x800385E0, total_14 + delta_14);
    total_1c = r_u32(0x800385E8);
    delta_1c = r_u32(0x80039D10);
    total_20 = r_u32(0x800385EC);
    delta_20 = r_u32(0x80039CB8);
    w_u32(0x800385EC, total_20 + delta_20);
    w_u32(0x800385E8, total_1c + delta_1c);
    total_24 = r_u32(0x800385F0);
    delta_24 = r_u32(0x80039CC0);
    delta_28 = r_u32(0x80039CC4);
    delta_2c = r_u32(0x80039CEC);
    w_u32(0x800385F0, total_24 + delta_24);
    total_28 = r_u32(0x800385F4);
    total_2c = r_u32(0x800385F8);
    w_u32(0x800385F4, total_28 + delta_28 - delta_2c);
    w_u32(0x800385F8, total_2c + delta_2c);
    sum = r_u32(0x80039CF4);
    value = r_u32(0x80039CFC); sum += value;
    value = r_u32(0x80039D04); sum += value;
    value = r_u32(0x80039D0C); sum += value;
    total = r_u32(0x800385FC);
    w_u32(0x800385FC, total + sum);
    sum = r_u32(0x80039CDC);
    value = r_u32(0x80039CE4); sum += value;
    total = r_u32(0x80038600);
    w_u32(0x80038600, total + sum);
    sum = r_u32(0x80039CF0);
    value = r_u32(0x80039CF8); sum += value;
    value = r_u32(0x80039D00); sum += value;
    value = r_u32(0x80039D08); sum += value;
    total = r_u32(0x80038604);
    w_u32(0x80038604, total + sum);
    sum = r_u32(0x80039CD8);
    value = r_u32(0x80039CE0); sum += value;
    total = r_u32(0x80038608);
    w_u32(0x80038608, total + sum);
    destination = 0x80038772 + stage * 36 + record * 152;
    current_score = r_s16(0x8007C004);
    previous_score = r_s16(destination);
    score_bits = r_u16(0x8007C004);
    if (previous_score < current_score) w_u16(destination, score_bits);
    for (index = 0; index < 13; ++index) {
        sint16 delta = r_s16(0x80038D5E + index * 4);
        total = r_u32(0x8003860C + index * 4);
        w_u32(0x8003860C + index * 4, total + delta);
    }
    w_u32(0x8003866C, 1);
}

void sub_800628A4(void)
{
    uint32 awards, flags;
    FUNCTION_MARKER(0x800628A4, "SHELL.BIN");
    awards = sub_80062C6C(1);
    if (!awards) return;
    flags = r_u32(0x8003869C);
    w_u32(0x8003869C, flags | awards);
    if (awards & 0x800) {
        flags = r_u32(0x800386A0);
        w_u32(0x800386A0, flags | 0x80);
    }
    if (awards & 0x100) {
        flags = r_u32(0x80038644);
        w_u32(0x80038644, flags | 0xFE00000);
    }
}

void sub_8006294C(void)
{
    uint32 next_stage, group, record, flags, extra_flags, shift;
    FUNCTION_MARKER(0x8006294C, "SHELL.BIN");
    next_stage = r_u32(0x80039C84) + 1;
    group = r_u32(0x80039C88);
    record = r_u32(0x80038D90 + group * 12);
    if (sub_80062B48(1)) {
        shift = (sint32)group < 7 ? group : group - 1;
        flags = r_u32(0x800386A0);
        w_u32(0x800386A0, flags | (1u << (shift & 31)));
    }
    if ((sint32)next_stage < r_s32(0x80038D98 + group * 12)) return;
    w_u32(0x800387E8 + record * 152, 1);
    switch (group) {
    case 1:
        flags = r_u32(0x80038644);
        w_u32(0x80038644, flags | 0x180);
        break;
    case 2:
        flags = r_u32(0x80038644);
        w_u32(0x80038644, flags | 0x1E00);
        break;
    case 3:
        flags = r_u32(0x80038644);
        extra_flags = r_u32(0x80038648);
        w_u32(0x80038644, flags | 0x2000);
        w_u32(0x80038648, extra_flags | 0x20);
        break;
    case 4:
        flags = r_u32(0x80038644);
        w_u32(0x80038644, flags | 0xC000);
        break;
    case 5:
        flags = r_u32(0x80038644);
        w_u32(0x80038644, flags | 0xF0000);
        break;
    case 7:
        flags = r_u32(0x80038644);
        extra_flags = r_u32(0x80038648);
        w_u32(0x80038644, flags | 0x100000);
        w_u32(0x80038648, extra_flags | 0x40);
        break;
    }
}

uint32 sub_80062B48(uint8 stored_scores)
{
    uint32 group, table, record, count, index, offset, current_stage, achieved, shift;
    uint8 all_perfect = 1;
    sint16 current_score;
    FUNCTION_MARKER(0x80062B48, "SHELL.BIN");
    group = r_u32(0x80039C88);
    table = 0x80038D90 + group * 12;
    count = r_u32(table + 8);
    record = r_u32(table);
    if ((sint32)count > 0) {
        uint16 score_bits = r_u16(0x8007C004);
        current_stage = r_u32(0x80039C84);
        current_score = (sint16)score_bits;
        offset = record * 152;
        index = 0;
        do {
            sint16 score;
            if (index == current_stage && !stored_scores) score = current_score;
            else score = r_s16(0x80038772 + offset);
            if (score != 2) all_perfect = 0;
            count = r_u32(table + 8);
            ++index;
            offset += 36;
        } while ((sint32)index < (sint32)count);
    }
    group = r_u32(0x80039C88);
    shift = (sint32)group < 7 ? group : group - 1;
    if (!all_perfect) return 0;
    achieved = r_u32(0x800386A0);
    return (achieved & (1u << (shift & 31))) == 0;
}

uint32 sub_80062C6C(uint8 stored_scores)
{
    uint32 result = 0, near_perfect_groups = 0, complete_groups = 0, perfect_groups = 0;
    uint32 current_stage, current_group, next_stage, group, table;
    FUNCTION_MARKER(0x80062C6C, "SHELL.BIN");
    current_stage = r_u32(0x80039C84);
    current_group = r_u32(0x80039C88);
    next_stage = current_stage + 1;
    table = 0x80038D90;
    for (group = 0; group < 8; ++group, table += 12) {
        uint32 count, record, perfect = 0, index = 0, offset;
        uint8 complete = 0;
        if (group == 6) continue;
        count = r_u32(table + 8);
        record = r_u32(table);
        if ((sint32)count > 0) {
            uint16 score_bits = r_u16(0x8007C004);
            sint16 current_score = (sint16)score_bits;
            offset = record * 152;
            do {
                sint16 score;
                if (group == current_group && index == current_stage && !stored_scores) score = current_score;
                else score = r_s16(0x80038772 + offset);
                if (score == 2) ++perfect;
                count = r_u32(table + 8);
                ++index;
                offset += 36;
            } while ((sint32)index < (sint32)count);
        }
        if (group == current_group) {
            count = r_u32(table + 8);
            if ((sint32)next_stage >= (sint32)count) complete = 1;
        }
        if (!complete) {
            record = r_u32(table);
            complete = r_u32(0x800387EC + record * 152) != 0;
        }
        if (complete) ++complete_groups;
        count = r_u32(table + 8);
        if ((sint32)(perfect + 1) < (sint32)count) continue;
        if (group != current_group || (sint32)next_stage < (sint32)count) {
            record = r_u32(table);
            if (!r_u32(0x800387EC + record * 152)) continue;
        }
        {
            uint32 achieved = r_u32(0x8003869C);
            uint32 bit = 1 << group;
            ++near_perfect_groups;
            if (!(achieved & bit)) result |= bit;
        }
        count = r_u32(table + 8);
        if ((sint32)perfect >= (sint32)count) ++perfect_groups;
    }
    if (complete_groups >= 7) {
        uint8 final_complete = 0;
        uint32 achieved;
        if (r_u32(0x80039C84) == 2 && r_u32(0x80039C88) == 7) final_complete = 1;
        if (!final_complete) {
            uint32 record = r_u32(0x80038DE4);
            final_complete = r_u32(0x800387EC + record * 152) != 0;
        }
        if (!final_complete) return result;
        achieved = r_u32(0x8003869C);
        if (!(achieved & 0x200)) result |= 0x200;
        if (near_perfect_groups >= 4 && !(achieved & 0x400)) result |= 0x400;
        if (near_perfect_groups >= 7 && !(r_u32(0x8003869C) & 0x800)) result |= 0x800;
        if (perfect_groups >= 7 || r_u32(0x80038640)) {
            if (!(r_u32(0x8003869C) & 0x100)) result |= 0x100;
        }
    }
    return result;
}
