#include "batch.h"

static const SCREEN_CALLBACKS movie_callbacks = {
    .release = movie_screen_release,
    .enter = movie_screen_enter,
    .leave = movie_screen_leave,
    .draw = native_render_movie_screen,
    .movie_event = movie_screen_event,
};

static const SCREEN_CALLBACKS ctrl_callbacks = {
    .release = controls_menu_release,
    .enter = controls_menu_enter,
    .leave = controls_menu_leave,
    .draw = controls_menu_draw,
    .input = controls_menu_input,
    .event = controls_menu_event,
};

static const SCREEN_CALLBACKS audio_callbacks = {
    .release = audio_menu_release,
    .enter = audio_menu_enter,
    .leave = audio_menu_leave,
    .draw = audio_menu_draw,
    .input = audio_menu_input,
    .event = audio_menu_event,
};

static const SCREEN_CALLBACKS dwiemp_callbacks = {
    .release = dwiemp_menu_release,
    .enter = dwiemp_menu_enter,
    .leave = dwiemp_menu_leave,
    .draw = dwiemp_menu_draw,
    .input = dwiemp_menu_input,
    .event = dwiemp_menu_event,
};

static const SCREEN_CALLBACKS slide_callbacks = {
    .release = slide_menu_release,
    .enter = slide_menu_enter,
    .leave = slide_menu_leave,
    .draw = slide_menu_draw,
    .input = slide_menu_input,
    .event = slide_menu_event,
};

static const SCREEN_CALLBACKS postmis_callbacks = {
    .release = postmission_release,
    .enter = postmission_enter,
    .leave = postmission_leave,
    .draw = postmission_draw,
    .input = postmission_input,
    .event = postmission_event,
};

static const SCREEN_CALLBACKS pmeval_callbacks = {
    .release = postmission_evaluation_release,
    .enter = postmission_evaluation_enter,
    .leave = postmission_evaluation_leave,
    .draw = postmission_evaluation_draw,
    .input = postmission_evaluation_input,
    .event = postmission_evaluation_event,
};

static const SCREEN_CALLBACKS commend_callbacks = {
    .release = commendation_release,
    .enter = commendation_enter,
    .leave = commendation_leave,
    .draw = commendation_draw,
    .input = commendation_input,
    .event = commendation_event,
};

static const SCREEN_CALLBACKS eval_callbacks = {
    .release = evaluation_release,
    .enter = evaluation_enter,
    .leave = evaluation_leave,
    .draw = evaluation_draw,
    .input = evaluation_input,
    .event = evaluation_event,
};

static const SCREEN_CALLBACKS medals_callbacks = {
    .release = medals_menu_release,
    .enter = medals_menu_enter,
    .leave = medals_menu_leave,
    .draw = medals_menu_draw,
    .input = medals_menu_input,
    .event = medals_menu_event,
};

static const SCREEN_CALLBACKS pname_callbacks = {
    .release = name_entry_release,
    .enter = name_entry_begin,
    .leave = name_entry_clear_images,
    .draw = name_entry_draw,
    .input = name_entry_input,
    .event = name_entry_event,
};

static const SCREEN_CALLBACKS secret_callbacks = {
    .release = secret_menu_release,
    .enter = secret_menu_enter,
    .leave = secret_menu_leave,
    .draw = secret_menu_draw,
    .input = secret_menu_input,
    .event = secret_menu_event,
};

static const SCREEN_CALLBACKS multopt_callbacks = {
    .release = multiplayer_options_release,
    .enter = multiplayer_options_enter,
    .leave = multiplayer_options_leave,
    .draw = multiplayer_options_draw,
    .input = multiplayer_options_input,
    .event = multiplayer_options_event,
};

static const SCREEN_CALLBACKS video_callbacks = {
    .release = video_menu_release,
    .enter = video_menu_enter,
    .leave = video_menu_leave,
    .draw = video_menu_draw,
    .input = video_menu_input,
    .event = video_menu_event,
};

static const SCREEN_CALLBACKS mission_callbacks = {
    .release = mission_menu_release,
    .enter = mission_menu_enter,
    .leave = mission_menu_leave,
    .draw = mission_menu_draw,
    .input = mission_menu_input,
    .event = mission_menu_event,
};

static const SCREEN_CALLBACKS calib_callbacks = {
    .release = calibration_release,
    .enter = calibration_enter,
    .leave = calibration_leave,
    .draw = calibration_draw,
    .input = calibration_input,
    .event = calibration_event,
};

static const SCREEN_CALLBACKS config_callbacks = {
    .release = layout_menu_release,
    .enter = layout_menu_enter,
    .leave = layout_menu_leave,
    .draw = layout_menu_draw,
    .input = layout_menu_input,
    .event = layout_menu_event,
};

static const SCREEN_CALLBACKS brief_callbacks = {
    .release = briefing_release,
    .enter = briefing_enter,
    .leave = briefing_leave,
    .draw = briefing_draw,
    .input = briefing_input,
    .event = briefing_event,
};

static const SCREEN_CALLBACKS enigma_callbacks = {
    .release = enigma_close,
    .enter = enigma_open,
    .leave = enigma_clear_letters,
    .draw = enigma_menu_draw,
    .input = enigma_menu_input,
    .event = enigma_handle_event,
};

static const SCREEN_CALLBACKS uniform_callbacks = {
    .release = uniform_menu_release,
    .enter = uniform_menu_enter,
    .leave = uniform_menu_leave,
    .draw = uniform_menu_draw,
    .input = uniform_menu_input,
    .event = uniform_menu_event,
};

static const SCREEN_CALLBACKS option_callbacks = {
    .release = options_release,
    .enter = options_enter,
    .leave = options_leave,
    .draw = options_draw,
    .input = options_input,
    .event = options_event,
};

static const SCREEN_CALLBACKS war_callbacks = {
    .release = war_menu_release,
    .enter = war_menu_enter,
    .leave = war_menu_leave,
    .draw = war_menu_draw,
    .input = war_menu_input,
    .event = war_menu_event,
};

static const SCREEN_CALLBACKS play_callbacks = {
    .release = play_menu_release,
    .enter = play_menu_enter,
    .leave = play_menu_leave,
    .draw = play_menu_draw,
    .input = play_menu_input,
    .event = play_menu_event,
};

static const SCREEN_CALLBACKS dev_callbacks = {
    .release = developer_release,
    .enter = developer_enter,
    .leave = developer_leave,
    .draw = developer_draw,
    .input = developer_input,
    .event = developer_event,
};

static const SCREEN_CALLBACKS gallery_callbacks = {
    .release = gallery_menu_release,
    .enter = gallery_menu_enter,
    .leave = gallery_menu_leave,
    .draw = gallery_menu_draw,
    .input = gallery_menu_input,
    .event = gallery_menu_event,
};

static const SCREEN_CALLBACKS title_callbacks = {
    .release = title_menu_release,
    .enter = title_menu_enter,
    .leave = title_menu_leave,
    .draw = title_menu_draw,
    .input = title_menu_input,
    .event = title_menu_event,
};

static const SCREEN_CALLBACKS save_callbacks = {
    .progress = SCREEN_SAVE,
};

static const SCREEN_CALLBACKS load_callbacks = {
    .progress = SCREEN_LOAD,
};

/* one live title variant, separate movie screens sharing the same handlers */
SCREEN_LIST shell_screens;

static struct
{
    char name[28];
    const SCREEN_CALLBACKS *callbacks;
    SCREEN_STATE state;
} screens[] = {
    {"m_audio",           &audio_callbacks,   {0}},
    {"m_brief",           &brief_callbacks,   {0}},
    {"m_calib",           &calib_callbacks,   {0}},
    {"m_commend",         &commend_callbacks, {0}},
    {"m_config",          &config_callbacks,  {0}},
    {"m_ctrl",            &ctrl_callbacks,    {0}},
    {"m_dev",             &dev_callbacks,     {0}},
    {"m_dwiemp",          &dwiemp_callbacks,  {0}},
    {"m_enigma",          &enigma_callbacks,  {0}},
    {"m_eval",            &eval_callbacks,    {0}},
    {"m_gallery",         &gallery_callbacks, {0}},
    {"m_load",            &load_callbacks,    {0}},
    {"m_medals",          &medals_callbacks,  {0}},
    {"m_mission",         &mission_callbacks, {0}},
    {"m_movie_b1",        &movie_callbacks,   {0}},
    {"m_movie_b2",        &movie_callbacks,   {0}},
    {"m_movie_b3",        &movie_callbacks,   {0}},
    {"m_movie_b4",        &movie_callbacks,   {0}},
    {"m_movie_b5",        &movie_callbacks,   {0}},
    {"m_movie_b6",        &movie_callbacks,   {0}},
    {"m_movie_b7",        &movie_callbacks,   {0}},
    {"m_movie_b8",        &movie_callbacks,   {0}},
    {"m_movie_credit",    &movie_callbacks,   {0}},
    {"m_movie_demo",      &movie_callbacks,   {0}},
    {"m_movie_demo2",     &movie_callbacks,   {0}},
    {"m_movie_dwi",       &movie_callbacks,   {0}},
    {"m_movie_ea",        &movie_callbacks,   {0}},
    {"m_movie_g1",        &movie_callbacks,   {0}},
    {"m_movie_g2",        &movie_callbacks,   {0}},
    {"m_movie_g3",        &movie_callbacks,   {0}},
    {"m_movie_g4",        &movie_callbacks,   {0}},
    {"m_movie_g5",        &movie_callbacks,   {0}},
    {"m_movie_g6",        &movie_callbacks,   {0}},
    {"m_movie_g7",        &movie_callbacks,   {0}},
    {"m_movie_g8",        &movie_callbacks,   {0}},
    {"m_movie_moh",       &movie_callbacks,   {0}},
    {"m_movie_moh_medal", &movie_callbacks,   {0}},
    {"m_movie_mov_medal", &movie_callbacks,   {0}},
    {"m_multopt",         &multopt_callbacks, {0}},
    {"m_option",          &option_callbacks,  {0}},
    {"m_play",            &play_callbacks,    {0}},
    {"m_pmeval",          &pmeval_callbacks,  {0}},
    {"m_pname",           &pname_callbacks,   {0}},
    {"m_postmis",         &postmis_callbacks, {0}},
    {"m_save",            &save_callbacks,    {0}},
    {"m_secret",          &secret_callbacks,  {0}},
    {"m_slide",           &slide_callbacks,   {0}},
    {"m_title",           &title_callbacks,   {0}},
    {"m_uniform",         &uniform_callbacks, {0}},
    {"m_video",           &video_callbacks,   {0}},
    {"m_war",             &war_callbacks,     {0}},
};

void shell_reset_screens(void)
{
    shell_screens = (SCREEN_LIST){.preview.timer = 3, .slides = {.mission = 1, .page = 1, .bonus_page = 1}};
    for (uint32 i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i)
    {
        screens[i].state = (SCREEN_STATE){0};
    }
}

SCREEN_STATE *shell_screen_slot(const char *name)
{
    for (uint32 i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i) {
        if (shell_name_equal(screens[i].name, name)) {
            SCREEN_STATE *screen = &screens[i].state;
            screen->name = screens[i].name;
            return screen;
        }
    }
    return NULL;
}

void shell_bind_screen(SCREEN_STATE *screen, SHELL_ANIMATION_EVENT on_event)
{
    for (uint32 i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i)
    {
        if (&screens[i].state != screen)
            continue;
        screen->callbacks = screens[i].callbacks;
        screen->animation_event = on_event;
        screen->enter = screen->leave = screen->draw = screen->input = screen->event = 0;
        return;
    }
}

uint8 shell_enable_screen(SCREEN_STATE *screen, uint32 state_bytes)
{
    if (!screen || !screen->callbacks)
        return 0;
    const SCREEN_CALLBACKS *callbacks = screen->callbacks;
    screen->enter = callbacks->enter != NULL || callbacks->progress != SCREEN_NORMAL;
    screen->leave = callbacks->leave != NULL;
    screen->draw = callbacks->draw != NULL;
    screen->input = callbacks->input != NULL;
    screen->event = callbacks->event != NULL || callbacks->movie_event != NULL;
    /* keep the original arena limit for state now stored on the screen */
    if (state_bytes) {
        shell_resources.arena_used += state_bytes;
        if ((sint32)shell_resources.arena_used >= (sint32)shell_resources.arena_capacity) return 0;
    }
    return 1;
}

uint32 shell_run_callbacks(SCREEN_STATE *screen)
{
    const SCREEN_CALLBACKS *callbacks = screen->callbacks;
    uint32 result = 0;
    if (screen->enter)
    {
        if (callbacks->enter)
            callbacks->enter(screen);
        else if (callbacks->progress != SCREEN_NORMAL)
            progress_enter_screen(screen, callbacks->progress == SCREEN_LOAD);
    }
    if (screen->draw && callbacks->draw)
        callbacks->draw(screen);
    if (screen->input && callbacks->input)
        result = callbacks->input(screen);
    if (screen->event)
    {
        if (callbacks->event)
            callbacks->event(screen, result);
        else if (callbacks->movie_event)
            callbacks->movie_event(screen);
    }
    return result;
}
