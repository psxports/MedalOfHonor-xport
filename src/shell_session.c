#include "batch.h"

SHELL_SESSION shell_session;
LOADING_COLORS loading_colors;
SCREEN_TRANSITION screen_transition;
MULTIPLAYER_SETTINGS multiplayer_settings;
DEVELOPER_MENU developer_menu;

const MENU_SETTINGS audio_options = {
    {&game_settings.effects_volume, &game_settings.music_volume, &game_settings.sound_mode, &game_settings.dialogue}
};
const MENU_SETTINGS video_options = {
    {&game_settings.shake, &game_settings.flash, &game_settings.camera}
};
const MENU_SETTINGS multiplayer_options = {
    {&multiplayer_settings.game_type, &multiplayer_settings.weapons, &multiplayer_settings.map}
};

uint32 *menu_setting(const MENU_SETTINGS *options, uint32 item_id)
{
    if (!options || item_id >= 8)
        return NULL;
    return options->items[item_id];
}

/* full shell MIPS and Ghidra baseline: 24 words */
void shell_restore_progress(void)
{
    uint32 mission;
    uint32 stage;
    FUNCTION_MARKER(0x8006EB8C, "SHELL.BIN");
    shell_session.flow = 5;
    shell_session.unsaved = 0;
    shell_session.has_profile = 1;
    mission = player_progress.mission;
    stage = player_progress.stage;
    shell_session.mission = mission;
    shell_session.stage = stage;
    missions[mission].stage = stage;
}
