#include "shell_callbacks.h"

#include "psx_gpu.h"
#include "shell_archive.h"
#include "shell_calibration.h"
#include "shell_gallery.h"
#include "shell_mission.h"
#include "shell_models.h"
#include "shell_options.h"
#include "shell_play.h"
#include "shell_postmission.h"
#include "shell_progress.h"
#include "shell_screens.h"
#include "shell_secret.h"
#include "shell_title.h"
#include "shell_video.h"

static void draw_movie_frame(SCREEN_STATE *scr)
{
    /* the movie owns its own frame loop while the shell is suspended */
    gpu_frame_end();
    movie_scr_draw(scr);
    gpu_frame_begin();
}

static const SCREEN_CALLBACKS movie_callbacks = {
    .release = movie_scr_release,
    .enter = movie_scr_enter,
    .leave = movie_scr_leave,
    .draw = draw_movie_frame,
    .movie_event = movie_scr_event,
};

static const SCREEN_CALLBACKS ctrl_callbacks = {
    .release = controls_release,
    .enter = controls_enter,
    .leave = controls_leave,
    .draw = controls_draw,
    .input = controls_input,
    .event = controls_event,
};

static const SCREEN_CALLBACKS audio_callbacks = {
    .release = audio_release,
    .enter = audio_enter,
    .leave = audio_leave,
    .draw = audio_draw,
    .input = audio_input,
    .event = audio_event,
};

static const SCREEN_CALLBACKS dwiemp_callbacks = {
    .release = dwiemp_release,
    .enter = dwiemp_enter,
    .leave = dwiemp_leave,
    .draw = dwiemp_draw,
    .input = dwiemp_input,
    .event = dwiemp_event,
};

static const SCREEN_CALLBACKS slide_callbacks = {
    .release = slide_release,
    .enter = slide_enter,
    .leave = slide_leave,
    .draw = slide_draw,
    .input = slide_input,
    .event = slide_event,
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
    .release = medals_release,
    .enter = medals_enter,
    .leave = medals_leave,
    .draw = medals_draw,
    .input = medals_input,
    .event = medals_event,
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
    .release = secret_release,
    .enter = secret_enter,
    .leave = secret_leave,
    .draw = secret_draw,
    .input = secret_input,
    .event = secret_event,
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
    .release = video_release,
    .enter = video_enter,
    .leave = video_leave,
    .draw = video_draw,
    .input = video_input,
    .event = video_event,
};

static const SCREEN_CALLBACKS mission_callbacks = {
    .release = mission_release,
    .enter = mission_enter,
    .leave = mission_leave,
    .draw = mission_draw,
    .input = mission_input,
    .event = mission_event,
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
    .release = layout_release,
    .enter = layout_enter,
    .leave = layout_leave,
    .draw = layout_draw,
    .input = layout_input,
    .event = layout_event,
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
    .draw = enigma_draw,
    .input = enigma_input,
    .event = enigma_handle_event,
};

static const SCREEN_CALLBACKS uniform_callbacks = {
    .release = uniform_release,
    .enter = uniform_enter,
    .leave = uniform_leave,
    .draw = uniform_draw,
    .input = uniform_input,
    .event = uniform_event,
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
    .release = war_release,
    .enter = war_enter,
    .leave = war_leave,
    .draw = war_draw,
    .input = war_input,
    .event = war_event,
};

static const SCREEN_CALLBACKS play_callbacks = {
    .release = play_release,
    .enter = play_enter,
    .leave = play_leave,
    .draw = play_draw,
    .input = play_input,
    .event = play_event,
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
    .release = gallery_release,
    .enter = gallery_enter,
    .leave = gallery_leave,
    .draw = gallery_draw,
    .input = gallery_input,
    .event = gallery_event,
};

static const SCREEN_CALLBACKS title_callbacks = {
    .release = title_release,
    .enter = title_enter,
    .leave = title_leave,
    .draw = title_draw,
    .input = title_input,
    .event = title_event,
};

static const SCREEN_CALLBACKS save_callbacks = {
    .progress = SCREEN_SAVE,
};

static const SCREEN_CALLBACKS load_callbacks = {
    .progress = SCREEN_LOAD,
};

/* one live title variant, separate movie screens sharing the same handlers */
SCREEN_LIST shell_scrs;

static struct
{
    char name[28];
    const SCREEN_CALLBACKS *callbacks;
    SCREEN_STATE state;
} scrs[] = {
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
    shell_scrs = (SCREEN_LIST){
        .preview.timer = 3, .slides = {.mission = 1, .page = 1, .bonus_page = 1}
    };
    for (uint32 i = 0; i < sizeof(scrs) / sizeof(scrs[0]); ++i)
    {
        scrs[i].state = (SCREEN_STATE){0};
    }
}

SCREEN_STATE *shell_scr_slot(const char *name)
{
    for (uint32 i = 0; i < sizeof(scrs) / sizeof(scrs[0]); ++i)
    {
        if (shell_name_equal(scrs[i].name, name))
        {
            SCREEN_STATE *scr = &scrs[i].state;
            scr->name = scrs[i].name;
            return scr;
        }
    }
    return NULL;
}

void shell_bind_scr(SCREEN_STATE *scr, SHELL_ANIMATION_EVENT on_event)
{
    for (uint32 i = 0; i < sizeof(scrs) / sizeof(scrs[0]); ++i)
    {
        if (&scrs[i].state != scr)
            continue;
        scr->callbacks = scrs[i].callbacks;
        scr->anim_event = on_event;
        scr->enter = scr->leave = scr->draw = scr->input = scr->event = 0;
        return;
    }
}

uint8 shell_enable_scr(SCREEN_STATE *scr, uint32 state_bytes)
{
    if (!scr || !scr->callbacks)
        return 0;
    const SCREEN_CALLBACKS *callbacks = scr->callbacks;
    scr->enter = callbacks->enter != NULL || callbacks->progress != SCREEN_NORMAL;
    scr->leave = callbacks->leave != NULL;
    scr->draw = callbacks->draw != NULL;
    scr->input = callbacks->input != NULL;
    scr->event = callbacks->event != NULL || callbacks->movie_event != NULL;
    /* keep the original arena limit for state now stored on the screen */
    if (state_bytes)
    {
        shell_res.arena_used += state_bytes;
        if ((sint32)shell_res.arena_used >= (sint32)shell_res.arena_capacity)
            return 0;
    }
    return 1;
}

uint32 shell_run_callbacks(SCREEN_STATE *scr)
{
    const SCREEN_CALLBACKS *callbacks = scr->callbacks;
    uint32 input_event = 0;
    if (scr->enter)
    {
        if (callbacks->enter)
            callbacks->enter(scr);
        else if (callbacks->progress != SCREEN_NORMAL)
            progress_enter_scr(scr, callbacks->progress == SCREEN_LOAD);
    }
    if (scr->draw && callbacks->draw)
        callbacks->draw(scr);
    if (scr->input && callbacks->input)
        input_event = callbacks->input(scr);
    if (scr->event)
    {
        if (callbacks->event)
            callbacks->event(scr, input_event);
        else if (callbacks->movie_event)
            callbacks->movie_event(scr);
    }
    return input_event;
}
