#include "batch.h"

static void peer_score_line(uint32 data, uint32 text, uint32 y)
{
    uint32 identifier, channel, mask;
    identifier = (r_u8(data + 0x726) + 3) & 0xFF;
    channel = r_u8(data + 0x726);
    mask = (uint32)1 << (channel & 31);
    sub_8005ABFC(text, 170, y, 128, 128, 128, 0, 0xFFFFFFFF, identifier, mask, 0);
}

void level2p_sub_8007D0DC(uint32 owner, uint32 data)
{
    uint32 player, player_data, channel, name, end, clock, remaining, minutes, seconds;
    sint32 score;
    FUNCTION_MARKER(0x8007D0DC, "LEVEL2P.BIN");
    if (r_u32(0x800968CC)) return;
    level2p_sub_8007D0A4(owner, data);
    player = r_u32(0x8009943C); player_data = r_u32(player + 0x388);
    channel = r_u8(player_data + 0x726); name = level2p_sub_80087824(channel);
    score = r_s16(player_data + 0x716);
    sprintf_guest_string_integer_guest(data + 0x770, 0x8003D1B4, 11, name, score);
    player = r_u32(0x80099440); player_data = r_u32(player + 0x388);
    channel = r_u8(player_data + 0x726); name = level2p_sub_80087824(channel);
    score = r_s16(player_data + 0x716);
    sprintf_guest_string_integer_guest(data + 0x790, 0x8003D1B4, 11, name, score);
    peer_score_line(data, data + 0x770, 48);
    peer_score_line(data, data + 0x790, 60);
    end = r_u32(0x800968C4);
    if (end != 0xFFFFFFFF) {
        clock = r_u32(0x800968E4);
        minutes = 0; seconds = 0;
        if (clock < end) {
            remaining = end - clock;
            minutes = remaining / 1800;
            seconds = (remaining % 1800) / 30;
        }
        sprintf_guest_two_unsigned_guest(data + 0x7B0, 0x8003D1C0, 20, minutes, seconds);
        peer_score_line(data, data + 0x7B0, 72);
    }
    w_u32(data + 0x7D0, 1);
}

void level2p_sub_8007D430(uint32 owner, uint32 state)
{
    uint32 result, flags, weapon, row, sound, bank, sound_flags, model, asset;
    FUNCTION_MARKER(0x8007D430, "LEVEL2P.BIN");
    result = (uint32)level2p_sub_80076378(owner);
    if ((sint8)result == -1) return;
    flags = r_u32(state); weapon = r_u8(state + 0x55);
    w_u32(state, flags | 0x800);
    row = 0x8008F920 + weapon * 68;
    sound = (uint32)(sint32)r_s16(row + 0x1C);
    if ((sint32)sound >= 0) {
        flags = r_u16(row + 0x2A); bank = (uint32)(sint32)r_s16(row + 0x1E);
        sound_flags = (flags >> 3) & 2;
        if ((sint32)bank < 0) {
            model = r_u32(owner + 0x100); asset = r_u32(model + 8); bank = r_u16(asset + 0xC8);
        }
        multiplayer_play_voice((uint32)(sint32)(sint16)bank, sound, owner, 0x10000, 0, 0x8000, 0x3334, 0, 0, 0, sound_flags);
    }
    level2p_sub_8003F764(owner, 10, 0, 0);
    w_u32(state + 0x710, 1);
}
