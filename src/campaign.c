#include "batch.h"

void progress_apply_result(uint8 advance)
{
    uint32 flow, group, stage, count, record;
    FUNCTION_MARKER(0x800622D8, "SHELL.BIN");
    flow = shell_session.flow;
    if (flow == 4)
        return;
    if (shell_session.mode == 3)
        return;
    if (flow == 5 || (flow != 3 && flow != 0))
        return;
    group = shell_session.mission;
    stage = shell_session.stage;
    count = missions[group].stage_count;
    if ((sint32)(stage + 1) >= (sint32)count)
    {
        record = missions[group].record;
        campaign[record].complete = 1;
    }
    progress_carry_supplies();
    progress_update_stats();
    progress_grant_awards();
    progress_unlock_rewards();
    if (advance)
        progress_advance();
    else
    {
        group = shell_session.mission;
        stage = shell_session.stage;
        count = missions[group].stage_count;
        ++stage;
        if ((sint32)stage >= (sint32)count)
        {
            stage = 0;
            group = group == 5 ? 7 : group + 1;
        }
        if ((sint32)group < 8)
        {
            record = missions[group].record;
            campaign[record].stages[stage].available = 1;
        }
    }
    shell_session.flow = 5;
}

void progress_advance(void)
{
    uint32 group, stage, count, record;
    FUNCTION_MARKER(0x80062498, "SHELL.BIN");
    group = player_progress.mission;
    stage = missions[group].stage;
    missions[group].stage = stage + 1;
    group = player_progress.mission;
    stage = missions[group].stage;
    count = missions[group].stage_count;
    if ((sint32)stage >= (sint32)count)
    {
        uint32 next_group = group + 1;
        player_progress.mission = next_group;
        if (next_group == 6)
            player_progress.mission = group + 2;
        group = player_progress.mission;
        if ((sint32)group >= 8)
        {
            count = missions[7].stage_count;
            player_progress.mission = 7;
            missions[7].stage = count - 1;
        }
        else
        {
            missions[group].stage = 0;
            stage = 0;
        }
    }
    group = player_progress.mission;
    count = missions[group].stage;
    player_progress.stage = count;
    record = missions[group].record;
    campaign[record].stages[stage].available = 1;
}

void progress_carry_supplies(void)
{
    uint32 group, stage, count, record, index;
    FUNCTION_MARKER(0x800625BC, "SHELL.BIN");
    group = shell_session.mission;
    stage = shell_session.stage;
    count = missions[group].stage_count;
    record = missions[group].record;
    ++stage;
    if ((sint32)stage >= (sint32)count)
        return;
    for (index = 0; index < 13; ++index)
    {
        campaign[record].stages[stage].ammo[index] = mission_result.weapons[index].ammo;
    }
    campaign[record].stages[stage].health = mission_result.health;
}

void progress_update_stats(void)
{
    uint32 group, stage, record, index;
    uint32 delta_18, total_10, delta_10, total_14, delta_14, total_18;
    uint32 total_1c, delta_1c, total_20, delta_20;
    uint32 total_24, delta_24, delta_28, delta_2c, total_28, total_2c;
    uint32 sum, value, total;
    sint16 current_score, previous_score;
    uint16 score_bits;
    FUNCTION_MARKER(0x80062694, "SHELL.BIN");
    group = shell_session.mission;
    delta_18 = mission_stats.hits_taken;
    stage = missions[group].stage;
    total_10 = player_progress.shots;
    delta_10 = mission_stats.shots;
    record = missions[group].record;
    total_14 = player_progress.hits;
    player_progress.shots = total_10 + delta_10;
    delta_14 = mission_stats.hits;
    total_18 = player_progress.evaluation_totals[0];
    player_progress.evaluation_totals[0] = total_18 + delta_18;
    player_progress.hits = total_14 + delta_14;
    total_1c = player_progress.evaluation_totals[1];
    delta_1c = mission_stats.objects_destroyed;
    total_20 = player_progress.evaluation_totals[2];
    delta_20 = mission_stats.score;
    player_progress.evaluation_totals[2] = total_20 + delta_20;
    player_progress.evaluation_totals[1] = total_1c + delta_1c;
    total_24 = player_progress.evaluation_totals[3];
    delta_24 = mission_stats.hit_groups[0];
    delta_28 = mission_stats.hit_groups[1];
    delta_2c = mission_stats.part_hits[7];
    player_progress.evaluation_totals[3] = total_24 + delta_24;
    total_28 = player_progress.evaluation_totals[4];
    total_2c = player_progress.evaluation_totals[5];
    player_progress.evaluation_totals[4] = total_28 + delta_28 - delta_2c;
    player_progress.evaluation_totals[5] = total_2c + delta_2c;
    sum = mission_stats.part_hits[9];
    value = mission_stats.part_hits[11];
    sum += value;
    value = mission_stats.part_hits[13];
    sum += value;
    value = mission_stats.part_hits[15];
    sum += value;
    total = player_progress.evaluation_totals[6];
    player_progress.evaluation_totals[6] = total + sum;
    sum = mission_stats.part_hits[5];
    value = mission_stats.part_hits[1];
    sum += value;
    total = player_progress.evaluation_totals[7];
    player_progress.evaluation_totals[7] = total + sum;
    sum = mission_stats.part_hits[8];
    value = mission_stats.part_hits[10];
    sum += value;
    value = mission_stats.part_hits[12];
    sum += value;
    value = mission_stats.part_hits[14];
    sum += value;
    total = player_progress.evaluation_totals[8];
    player_progress.evaluation_totals[8] = total + sum;
    sum = mission_stats.part_hits[4];
    value = mission_stats.part_hits[0];
    sum += value;
    total = player_progress.evaluation_totals[9];
    player_progress.evaluation_totals[9] = total + sum;
    current_score = (sint16)shell_screens.rating;
    previous_score = campaign[record].stages[stage].score;
    score_bits = shell_screens.rating;
    if (previous_score < current_score)
        campaign[record].stages[stage].score = (sint16)score_bits;
    for (index = 0; index < 13; ++index)
    {
        sint16 delta = (sint16)mission_result.weapons[index].count;
        total = player_progress.weapon_totals[index];
        player_progress.weapon_totals[index] = total + delta;
    }
    player_progress.refresh_evaluation = 1;
}

void progress_grant_awards(void)
{
    uint32 awards, flags;
    FUNCTION_MARKER(0x800628A4, "SHELL.BIN");
    awards = progress_new_awards(1);
    if (!awards)
        return;
    flags = player_progress.awards;
    player_progress.awards = flags | awards;
    if (awards & 0x800)
    {
        flags = player_progress.unlocked_cheats;
        player_progress.unlocked_cheats = flags | 0x80;
    }
    if (awards & 0x100)
    {
        flags = player_progress.characters;
        player_progress.characters = flags | 0xFE00000;
    }
}

void progress_unlock_rewards(void)
{
    uint32 next_stage, group, record, flags, extra_flags, shift;
    FUNCTION_MARKER(0x8006294C, "SHELL.BIN");
    next_stage = shell_session.stage + 1;
    group = shell_session.mission;
    record = missions[group].record;
    if (progress_earned_cheat(1))
    {
        shift = (sint32)group < 7 ? group : group - 1;
        flags = player_progress.unlocked_cheats;
        player_progress.unlocked_cheats = flags | (1u << (shift & 31));
    }
    if ((sint32)next_stage < (sint32)missions[group].stage_count)
        return;
    campaign[record].gallery = 1;
    switch (group)
    {
        case 1:
            flags = player_progress.characters;
            player_progress.characters = flags | 0x180;
            break;
        case 2:
            flags = player_progress.characters;
            player_progress.characters = flags | 0x1E00;
            break;
        case 3:
            flags = player_progress.characters;
            extra_flags = player_progress.maps;
            player_progress.characters = flags | 0x2000;
            player_progress.maps = extra_flags | 0x20;
            break;
        case 4:
            flags = player_progress.characters;
            player_progress.characters = flags | 0xC000;
            break;
        case 5:
            flags = player_progress.characters;
            player_progress.characters = flags | 0xF0000;
            break;
        case 7:
            flags = player_progress.characters;
            extra_flags = player_progress.maps;
            player_progress.characters = flags | 0x100000;
            player_progress.maps = extra_flags | 0x40;
            break;
    }
}

uint32 progress_earned_cheat(uint8 stored_scores)
{
    uint32 group, record, count, index, current_stage, achieved, shift;
    uint8 all_perfect = 1;
    sint16 current_score;
    FUNCTION_MARKER(0x80062B48, "SHELL.BIN");
    group = shell_session.mission;
    count = missions[group].stage_count;
    record = missions[group].record;
    if ((sint32)count > 0)
    {
        uint16 score_bits = shell_screens.rating;
        current_stage = shell_session.stage;
        current_score = (sint16)score_bits;
        index = 0;
        do
        {
            sint16 score;
            if (index == current_stage && !stored_scores)
                score = current_score;
            else
                score = campaign[record].stages[index].score;
            if (score != 2)
                all_perfect = 0;
            count = missions[group].stage_count;
            ++index;
        } while ((sint32)index < (sint32)count);
    }
    group = shell_session.mission;
    shift = (sint32)group < 7 ? group : group - 1;
    if (!all_perfect)
        return 0;
    achieved = player_progress.unlocked_cheats;
    return (achieved & (1u << (shift & 31))) == 0;
}

uint32 progress_new_awards(uint8 stored_scores)
{
    uint32 result = 0, near_perfect_groups = 0, complete_groups = 0, perfect_groups = 0;
    uint32 current_stage, current_group, next_stage, group;
    FUNCTION_MARKER(0x80062C6C, "SHELL.BIN");
    current_stage = shell_session.stage;
    current_group = shell_session.mission;
    next_stage = current_stage + 1;
    for (group = 0; group < 8; ++group)
    {
        uint32 count, record, perfect = 0, index = 0;
        uint8 complete = 0;
        if (group == 6)
            continue;
        count = missions[group].stage_count;
        record = missions[group].record;
        if ((sint32)count > 0)
        {
            uint16 score_bits = shell_screens.rating;
            sint16 current_score = (sint16)score_bits;
            do
            {
                sint16 score;
                if (group == current_group && index == current_stage && !stored_scores)
                    score = current_score;
                else
                    score = campaign[record].stages[index].score;
                if (score == 2)
                    ++perfect;
                count = missions[group].stage_count;
                ++index;
            } while ((sint32)index < (sint32)count);
        }
        if (group == current_group)
        {
            count = missions[group].stage_count;
            if ((sint32)next_stage >= (sint32)count)
                complete = 1;
        }
        if (!complete)
        {
            record = missions[group].record;
            complete = campaign[record].complete != 0;
        }
        if (complete)
            ++complete_groups;
        count = missions[group].stage_count;
        if ((sint32)(perfect + 1) < (sint32)count)
            continue;
        if (group != current_group || (sint32)next_stage < (sint32)count)
        {
            record = missions[group].record;
            if (!campaign[record].complete)
                continue;
        }
        {
            uint32 achieved = player_progress.awards;
            uint32 bit = 1 << group;
            ++near_perfect_groups;
            if (!(achieved & bit))
                result |= bit;
        }
        count = missions[group].stage_count;
        if ((sint32)perfect >= (sint32)count)
            ++perfect_groups;
    }
    if (complete_groups >= 7)
    {
        uint8 final_complete = 0;
        uint32 achieved;
        if (shell_session.stage == 2 && shell_session.mission == 7)
            final_complete = 1;
        if (!final_complete)
        {
            uint32 record = missions[7].record;
            final_complete = campaign[record].complete != 0;
        }
        if (!final_complete)
            return result;
        achieved = player_progress.awards;
        if (!(achieved & 0x200))
            result |= 0x200;
        if (near_perfect_groups >= 4 && !(achieved & 0x400))
            result |= 0x400;
        if (near_perfect_groups >= 7 && !(player_progress.awards & 0x800))
            result |= 0x800;
        if (perfect_groups >= 7 || player_progress.captain_dye)
        {
            if (!(player_progress.awards & 0x100))
                result |= 0x100;
        }
    }
    return result;
}
