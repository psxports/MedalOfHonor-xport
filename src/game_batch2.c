#include "game_shell_signatures.h"
#include "batch.h"
#include "xport_trace.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 shell_step_lighting(SHELL_MODEL *model);

/* inline COP2 uses the shared GTE register bank */
static void shell_renderer_load_vector(const SVECTOR *vertex, uint32 slot)
{
    uint32 words[2];
    memcpy(words, vertex, sizeof(words));
    xport_gte_write_data(slot * 2u, words[0]);
    xport_gte_write_data(slot * 2u + 1u, words[1]);
}

static uint32 shell_renderer_flag(void)
{
    return xport_gte_read_control(31u);
}

static uint32 shell_renderer_project(const SVECTOR *vertex, uint32 *xy, uint32 *projection, uint32 *flag)
{
    sint32 screen, depth_cue, status;
    SVECTOR point = *vertex;
    sint32 depth = RotTransPers(&point,
        &screen, &depth_cue, &status);
    *xy = screen;
    *projection = depth_cue;
    *flag = status;
    return depth;
}

static uint32 shell_renderer_outside(const XY points[3])
{
    return (points[0].y < 0 && points[1].y < 0 && points[2].y < 0) ||
        (points[0].y > 239 && points[1].y > 239 && points[2].y > 239) ||
        (points[0].x < 0 && points[1].x < 0 && points[2].x < 0) ||
        (points[0].x > 511 && points[1].x > 511 && points[2].x > 511);
}

static void shell_renderer_store_rgb(RGBC *destination, uint32 color)
{
    destination->r = (uint8)color;
    destination->g = (uint8)(color >> 8);
    destination->b = (uint8)(color >> 16);
}

uint32 shell_draw_model(SHELL_MODEL *model, uint32 flags)
{
    uint32 alternate, buffer, *ordering = NULL, type, depth_bias;
    uint32 face, vertex, plane, flag, clip, depth;
    const SVECTOR *vertices;
    uint32 colors[3], *entry, projection;
    uint32 u_offset = 0u, v_offset = 0u;
    PSX_RECT disabled_window;
    FUNCTION_MARKER(0x80053C8Cu, "SHELL.BIN");
    alternate = model->alternate;
    buffer = shell_display.page;
    if (alternate != 0u)
        ordering = shell_display.current->secondary_ot;
    if (!ordering)
        ordering = shell_display.current->primary_ot;
    if (model->packets) shell_renderer.submitted_faces += model->face_count;
    if (model->skip_bounds == 0u) {
        for (plane = 0u; plane < 4u; ++plane) {
            uint32 visible = 0u;
            for (vertex = 0u; vertex < 8u; ++vertex) {
                uint32 xy;
                depth = shell_renderer_project(&model->bounds[vertex],
                    &xy, &projection, &flag);
                if (depth < 1249u && (sint32)flag >= 0) {
                    sint32 coordinate;
                    if (plane == 0u) coordinate = (sint16)(xy >> 16);
                    else if (plane == 1u) coordinate = 511 - (sint16)xy;
                    else if (plane == 2u) coordinate = 239 - (sint16)(xy >> 16);
                    else coordinate = (sint16)xy;
                    if (coordinate >= 0) { visible = 1u; break; }
                }
            }
            if (visible == 0u) return 1u;
        }
    }
    depth_bias = model->depth_bias;
    shell_step_lighting(model);
    type = model->type;
    if (type <= 6u) {
        if (type == 4u) {
            memset(&disabled_window, 0, sizeof(disabled_window));
            u_offset = model->scroll_mask[0] & (model->scroll[0] >> 16);
            v_offset = model->scroll_mask[1] & (model->scroll[1] >> 16);
            model->scroll[0] += model->scroll_step[0];
            model->scroll[1] += model->scroll_step[1];
        }
        model->vertices = model->current->current->vertices;
        vertices = (type == 3 || type == 4) && model->morph ? model->morph_vertices : model->vertices;
        for (face = 0; face < model->face_count; ++face) {
            const SHELL_FACE *triangle = &model->faces[face];
            SHELL_FACE_PACKETS *packets = &model->packets->faces[face];
            XY points[3];
            if (type == 2 && (flags & 2)) memcpy(&packets->textured.base[buffer].rgbc, model->tint, 3);
            for (vertex = 0; vertex < 3; ++vertex) {
                shell_renderer_load_vector(&vertices[triangle->vertex[vertex]], vertex);
            }
            xport_gte_execute(0x280030u);
            flag = shell_renderer_flag();
            xport_gte_execute(0x1400006u);
            clip = xport_gte_read_data(24u);
            for (vertex = 0u; vertex < 3u; ++vertex) {
                points[vertex].xy = xport_gte_read_data(12u + vertex);
                if (type == 0) packets->flat[buffer].p[vertex] = points[vertex];
                else if (type == 1) packets->shaded[buffer].p[vertex].xy = points[vertex];
                else if (type == 3 || type == 4) packets->lit.base[buffer].p[vertex].xy = points[vertex];
                else packets->textured.base[buffer].p[vertex].xy = points[vertex];
            }
            projection = xport_gte_read_data(8u);
            xport_gte_execute(0x158002Du);
            depth = xport_gte_read_data(7u);
            if (depth >= 1249u || (sint32)flag < 0 || (sint32)clip <= 0) goto rejected;
            if (type == 1u || type == 3u || type == 4u) {
                for (vertex = 0u; vertex < 3u; ++vertex) {
                    shell_renderer_load_vector(&model->normals[triangle->normal[vertex]], vertex);
                }
                uint32 tint;
                memcpy(&tint, model->tint, sizeof(tint));
                xport_gte_write_data(6u, tint);
                xport_gte_execute(0x118043Fu);
            }
            if (shell_renderer_outside(points) != 0u) goto rejected;
            uint32 slot = depth - depth_bias + 256;
            if (slot >= 1536 || (type == 6 && !slot)) abort();
            entry = &ordering[slot];
            if (type == 0) {
                AddPrim(entry, &packets->flat[buffer]);
            } else if (type == 2 || type == 5 || type == 6) {
                POLY_FT3 *poly = &packets->textured.base[buffer];
                if (type == 6) {
                    AddPrim(entry, poly);
                    poly = &packets->textured.blend[buffer];
                    for (vertex = 0; vertex < 3; ++vertex) {
                        poly->p[vertex].xy = points[vertex];
                    }
                    --entry;
                }
                if (type != 2) {
                    for (vertex = 0; vertex < 3; ++vertex) {
                        const uint8 *uv = model->normal_uv[triangle->vertex[vertex]];
                        poly->p[vertex].uv.u = uv[0];
                        poly->p[vertex].uv.v = uv[1];
                    }
                }
                AddPrim(entry, poly);
            } else {
                if (type == 1) {
                    AddPrim(entry, &packets->shaded[buffer]);
                } else {
                    POLY_GT3 *poly = &packets->lit.base[buffer];
                    if (type == 4) {
                        DR_TWIN *disable = &packets->lit.disable[buffer];
                        SetTexWindow(disable, &disabled_window);
                        AddPrim(entry, disable);
                        for (vertex = 0; vertex < 3; ++vertex) {
                            poly->p[vertex].uv.u = (uint8)(triangle->uv[vertex][0] + u_offset);
                            poly->p[vertex].uv.v = (uint8)(triangle->uv[vertex][1] + v_offset);
                        }
                    }
                    AddPrim(entry, poly);
                    if (type == 4) {
                        DR_TWIN *enable = &packets->lit.enable[buffer];
                        SetTexWindow(enable, &model->window);
                        AddPrim(entry, enable);
                    }
                }
                for (vertex = 0; vertex < 3; ++vertex) {
                    colors[vertex] = xport_gte_read_data(20u + vertex);
                }
                for (vertex = 0; vertex < 3; ++vertex) {
                    RGBC *rgb = type == 1 ? &packets->shaded[buffer].p[vertex].rgbc :
                        &packets->lit.base[buffer].p[vertex].rgbc;
                    shell_renderer_store_rgb(rgb, colors[vertex]);
                }
            }
            continue;
rejected:
            ++shell_renderer.rejected_faces;
        }
        if (shell_renderer.draw_bounds != 0u)
            shell_draw_bounds(model, ordering);
        if (type == 1u || type == 3u || type == 4u)
            if (shell_renderer.draw_normals != 0u)
                shell_draw_normals_noop();
    }
    if (!model->morph) {
        model->frame_time += model->frame_step;
        model->wrapped = 0;
        if ((sint32)model->frame_limit < (sint32)model->frame_time) {
            SHELL_SEQUENCE *sequence = model->current;
            model->frame_time = model->frame_start;
            sequence->current = sequence->current->next;
            if (sequence->current) return 0;
            sequence->current = sequence->first;
            model->wrapped = 1;
        }
    }
    return 0;
}

TITLE_MENU title_menu;

void title_menu_event(SCREEN_STATE *screen, uint32 result)
{
    SHELL_GROUP *selected;
    SCREEN_STATE *target;
    uint32 mission;
    uint32 sample, saved_rate, index, delay_second, delay_third;
    sint32 random_value;
    char movie_name[64];
    FUNCTION_MARKER(0x80059030, "SHELL.BIN");
    if (title_menu.waiting_for_voice != 0) {
        uint32 voice = title_menu.selection_voice;
        uint8 key = voice == (uint32)-1 ? shell_audio.available[15] : shell_audio.key_status[voice];
        if (key != 1 || (sint32)title_menu.voice_frames >= 41) {
            title_menu.waiting_for_voice = 0;
            shell_fade_out();
        }
        title_menu.voice_frames = title_menu.voice_frames + 1;
    }
    if (screen_transition.complete == 0) return;
    if (screen_transition.direction == 2) {
        uint32 voice = title_menu.loop_voice;
        if (voice == (uint32)-1) shell_audio.last_voice = (shell_audio.last_voice & 0x00FFFFFFu) | 0x01000000u;
        else shell_audio.muted[voice] = 1;
        draft_missing_call(0x8001E42C, (uint32)(sint32)(sint16)voice, (uint32)0, (uint32)0);
        screen->title_selection = screen->selected;
        SHELL_ANIM_ITEM *item = screen->animations.first;
        screen->leave = 1;
        while (item != 0) {
            shell_skip_animation_frame(item->animation);
            item = item->next;
        }
        if (title_menu.demo_requested != 0) {
            target = shell_find_screen("m_movie_demo");
            shell_screens.active = target;
            title_menu.demo_toggle = title_menu.demo_toggle == 0;
            return;
        }
        if (title_menu.developer_requested != 0) {
            shell_screens.active = shell_find_screen("m_dev");
            return;
        }
        memset(movie_name, 0, sizeof(movie_name));
        selected = screen->selected;
        index = selected->index;
        if (index == 3) {
            mission = player_progress.mission;
            if (mission == 6) player_progress.mission = 7;
            mission = player_progress.mission;
            snprintf(movie_name, sizeof(movie_name),
                "m_movie_b%d", (sint32)(mission + 1));
            shell_screens.active = shell_find_screen(movie_name);
            movie_route.return_to_title = 1;
            return;
        }
        if (index >= 2) {
            shell_screens.active = selected->target;
            return;
        }
        mission = player_progress.mission;
        if (missions[mission].stage == 0) {
            if (mission == 6) player_progress.mission = 7;
            mission = player_progress.mission;
            snprintf(movie_name, sizeof(movie_name),
                "m_movie_b%d", (sint32)(mission + 1));
            shell_screens.active = shell_find_screen(movie_name);
            movie_route.return_to_title = 0;
        } else {
            shell_screens.active = shell_find_screen("m_brief");
        }
        shell_prepare_level(1u);
        return;
    }
    if ((sint16)title_menu.sample_pair_delay < 1) {
        random_value = (sint32)random_next();
        sample = random_value % 2 + 1;
        shell_play_sample(sample);
        random_value = (sint32)random_next();
        title_menu.sample_pair_delay = random_value % 300 + 150;
    } else if ((sint16)title_menu.pitch_sample_delay < 1) {
        random_value = (sint32)random_next();
        sample = random_value % 2 + 8;
        SHELL_SOUND_BANK *bank = shell_audio.bank;
        saved_rate = bank ? bank->rate : 0;
        random_value = (sint32)random_next();
        if (bank) bank->rate = random_value % 49152 + 49152;
        shell_play_sample(sample);
        random_value = (sint32)random_next();
        if (bank) bank->rate = saved_rate;
        title_menu.pitch_sample_delay = random_value % 300 + 150;
    } else if ((sint16)title_menu.sample_zero_delay < 1) {
        shell_play_sample(0);
        random_value = (sint32)random_next();
        title_menu.sample_zero_delay = random_value % 300 + 150;
    }
    title_menu.sample_pair_delay = title_menu.sample_pair_delay - 1;
    delay_second = title_menu.pitch_sample_delay;
    delay_third = title_menu.sample_zero_delay;
    title_menu.pitch_sample_delay = delay_second - 1;
    title_menu.sample_zero_delay = delay_third - 1;
    if (result == 5) {
        title_menu.developer_requested = 1;
        shell_fade_out();
    }
    if (result == 10) {
        shell_fade_out();
        return;
    }
    if (result == 2) {
        static const char *const names[4] = {"m_option", "m_gallery", "m_war", "m_play"};
        static const uint32 samples[4] = {10, 25, 30, 40};
        for (index = 0; index < 4; ++index) {
            selected = screen->selected;
            target = selected->target;
            if (target && shell_name_equal(names[index], target->name)) break;
        }
        if (index < 4) {
            shell_fade_out();
            shell_play_sample(samples[index]);
        } else if (screen->selected->index == 3) {
            random_value = (sint32)random_next();
            title_menu.waiting_for_voice = 1;
            title_menu.voice_frames = 0;
            shell_play_sample(random_value % 3 + 50);
            title_menu.selection_voice = shell_audio.last_voice;
        } else {
            shell_fade_out();
            shell_play_sample(6);
        }
    }
    if (result == 3 || result == 4) shell_move_selection(screen, result == 4);
}

void shell_prepare_level(uint32 mode)
{
    uint32 mission, variant, group, index;
    FUNCTION_MARKER(0x80062108u, "SHELL.BIN");
    shell_session.mode = mode;
    if (mode != 3u) {
        if (mode == 2u) {
            variant = multiplayer_settings.map;
            level_selection.mission = 11u;
            level_selection.level = variant;
            shell_session.previous_flow = shell_session.flow;
        } else {
            mission = player_progress.mission;
            if (mission == 6u) player_progress.mission = 7u;
            mission = player_progress.mission;
            shell_session.mission = mission;
            variant = missions[mission].stage;
            shell_session.stage = variant;
            level_selection.level = variant;
            if (mission == 7u && variant == 2u) {
                level_selection.level = 3u;
                campaign[8].stages[3] = campaign[8].stages[2];
            }
            mission = player_progress.mission;
            group = missions[mission].record;
            variant = level_selection.level;
            level_selection.mission = group;
            if (campaign[group].stages[variant].score == -1)
                player_progress.active_cheats &= 3u;
        }
    }
    for (index = 0u; index < 13u; ++index) {
        mission_result.weapons[index].count = 0u;
        mission_result.weapons[index].ammo = 0xFFFFu;
    }
    mission_result.objectives = 0u;
    mission_result.completed = 0u;
    mission_result.success = 0u;
    mission_result.health = 0u;
}

uint32 shell_release_layer_assets(SCREEN_STATE *screen)
{
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    SHELL_TEXTURE_LIST *texture;
    uint32 field;
    SHELL_MODEL *model;
    SHELL_WIDGET *widget;
    FUNCTION_MARKER(0x8004BAF0u, "SHELL.BIN");
    if (!screen) return (uint32)-2;
    for (field = 0; field < 2; ++field) {
        group = screen->layers[field];
        image = group ? group->first_image : 0u;
        while (image) {
            texture = image->texture;
            if (texture) {
                if (shell_release_textures(texture) < 0) return (uint32)-4;
                image->texture = 0u;
            }
            image = image->next;
        }
    }
    for (field = 0; field < 2; ++field) {
        group = screen->layers[field];
        widget = group ? group->first_widget : NULL;
        while (widget) {
            model = widget->model;
            if (model) {
                shell_release_model(model);
                widget->model = 0u;
            }
            texture = widget->texture;
            if (texture) { shell_release_textures(texture); widget->texture = 0u; }
            texture = widget->second_texture;
            if (texture) { shell_release_textures(texture); widget->second_texture = 0u; }
            widget = widget->next;
        }
    }
    return 0u;
}

static SHELL_GROUP *shell_brief_group(SCREEN_STATE *screen, uint32 wanted)
{
    SHELL_GROUP *group;
    if (!screen || (sint32)(screen->group_count - 1u) < (sint32)wanted) return NULL;
    group = screen->first_group;
    while (group && group->index != wanted) {
        group = group->next;
    }
    return group;
}



void briefing_set_image_names(SCREEN_STATE *screen)
{
    static const uint32 image_indices[3] = {0u, 2u, 1u};
    static const char sides[] = "lrs";
    SHELL_GROUP *group;
    SHELL_IMAGE *image;
    uint32 panel, position, mission, level, length;
    char filename[64];
    FUNCTION_MARKER(0x8003F068u, "SHELL.BIN");
    for (panel = 0u; panel < 3u; ++panel) {
        group = shell_brief_group(screen, panel);
        for (position = 0u; position < 3u; ++position) {
            image = shell_find_image(group, image_indices[position]);
            mission = player_progress.mission;
            level = missions[mission].stage;
            snprintf(filename, sizeof(filename), "mbrief\\m%d\\l%d\\%u%c.tim",
                (sint32)(mission + 1u), (sint32)(level + 1u), panel + 1u, sides[position]);
            length = (uint32)strlen(filename) + 1u;
            if (image) {
                if (length > sizeof(image->name)) abort();
                memcpy(image->name, filename, length);
            }
        }
    }
}

void briefing_enter(SCREEN_STATE *screen)
{
    SHELL_GROUP *selected;
    uint32 mission, level;
    char filename[64];
    FUNCTION_MARKER(0x8003EF24u, "SHELL.BIN");
    mission = player_progress.mission;
    if (mission == 6u) player_progress.mission = 7u;
    mission = player_progress.mission;
    level = missions[mission].stage;
    snprintf(filename, sizeof(filename), "data\\scr2\\mbrief\\m%d\\%d.rsc",
        (sint32)(mission + 1u), (sint32)(level + 1u));
    briefing_set_image_names(screen);
    shell_load_screen_resource(screen, filename, 1);
    screen->launch_mission = 0;
    selected = shell_brief_group(screen, 0u);
    screen->selected = selected;
}

#ifdef _DEBUG
static void shell_log_setting(const char *label, sint32 value)
{
    printf("\n%s: %d", label, value);
    fflush(stdout);
}
#endif

void shell_shutdown(void)
{
#ifdef _DEBUG
    static const struct { const char *label; const uint8 *setting; } calibration[] = {
        {"player_1_dual_shock", &pad_calibration[0].enabled},
        {"player_1_pad_1_center_x", &pad_calibration[0].sticks[0].points[0].x},
        {"player_1_pad_1_center_y", &pad_calibration[0].sticks[0].points[0].y},
        {"player_1_pad_1_upper_left_x", &pad_calibration[0].sticks[0].points[1].x},
        {"player_1_pad_1_upper_left_y", &pad_calibration[0].sticks[0].points[1].y},
        {"player_1_pad_1_lower_right_x", &pad_calibration[0].sticks[0].points[3].x},
        {"player_1_pad_1_lower_right_y", &pad_calibration[0].sticks[0].points[3].y},
        {"player_1_pad_2_center_x", &pad_calibration[0].sticks[1].points[0].x},
        {"player_1_pad_2_center_y", &pad_calibration[0].sticks[1].points[0].y},
        {"player_1_pad_2_upper_left_x", &pad_calibration[0].sticks[1].points[1].x},
        {"player_1_pad_2_upper_left_y", &pad_calibration[0].sticks[1].points[1].y},
        {"player_1_pad_2_lower_right_x", &pad_calibration[0].sticks[1].points[3].x},
        {"player_1_pad_2_lower_right_y", &pad_calibration[0].sticks[1].points[3].y},
        {"player_2_dual_shock", &pad_calibration[1].enabled},
        {"player_2_pad_1_center_x", &pad_calibration[1].sticks[0].points[0].x},
        {"player_2_pad_1_center_y", &pad_calibration[1].sticks[0].points[0].y},
        {"player_2_pad_1_upper_left_x", &pad_calibration[1].sticks[0].points[1].x},
        {"player_2_pad_1_upper_left_y", &pad_calibration[1].sticks[0].points[1].y},
        {"player_2_pad_1_lower_right_x", &pad_calibration[1].sticks[0].points[3].x},
        {"player_2_pad_1_lower_right_y", &pad_calibration[1].sticks[0].points[3].y},
        {"player_2_pad_2_center_x", &pad_calibration[1].sticks[1].points[0].x},
        {"player_2_pad_2_center_y", &pad_calibration[1].sticks[1].points[0].y},
        {"player_2_pad_2_upper_left_x", &pad_calibration[1].sticks[1].points[1].x},
        {"player_2_pad_2_upper_left_y", &pad_calibration[1].sticks[1].points[1].y},
        {"player_2_pad_2_lower_right_x", &pad_calibration[1].sticks[1].points[3].x},
        {"player_2_pad_2_lower_right_y", &pad_calibration[1].sticks[1].points[3].y},
    };
    uint32 index;
#endif
    PSX_RECT rectangle = {0, 0, 1024, 512};
    SHELL_TEXTURE_LIST *resource;
    uint8 red, green, blue;
    FUNCTION_MARKER(0x80060D1Cu, "SHELL.BIN");
    if (!level_selection.level || shell_session.mode == 2u) {
        red = 152u; green = 80u; blue = 32u;
    } else {
        red = 229u; green = 138u; blue = 65u;
    }
    shell_resources.loading.exit_color[0] = red; loading_colors.to_level[0] = red;
    shell_resources.loading.exit_color[1] = green; loading_colors.to_level[1] = green;
    shell_resources.loading.exit_color[2] = blue; loading_colors.to_level[2] = blue;
    ClearImage(&rectangle, 0u, 0u, 0u);
    DrawSync(0);
    resource = shell_resources.loading.images[0];
    shell_resources.loading.initial = 0;
    shell_resources.loading.progress = 24;
    shell_release_textures(resource);
    shell_release_textures(shell_resources.loading.images[1]);
    shell_resources.loading.images[1] = 0u; shell_resources.loading.images[0] = 0u;
    shell_update_loading(0u);
    shell_close_sound_bank();
    shell_free_vab_headers();
    shell_release_shared_archive();
    shell_update_loading(3u);
    shell_destroy_screens();
    shell_shutdown_audio();
    PadStopCom();
    /* retain the GPU wait from the omitted card teardown */
    DrawSync(0);
    sub_8001D180();
    shell_update_loading(3u);
    shell_release_textures(shell_resources.loading.images[0]);
    resource = shell_resources.loading.images[1];
    shell_resources.loading.images[0] = 0;
    shell_release_textures(resource);
    shell_resources.loading.images[1] = 0;
    shell_release_display(0u);
    shell_release_work_buffer();
    shell_release_arena();
#ifdef _DEBUG
    printf("\n\nShell game settings after shell quits...");
    fflush(stdout);
    printf("\n========================================");
    fflush(stdout);
    shell_log_setting("game_player_mode", (sint32)player_progress.player_mode);
    shell_log_setting("difficulty", (sint32)(sint8)level_selection.difficulty);
    shell_log_setting("music_volume", (sint32)game_settings.music_volume);
    shell_log_setting("sound_fx_status", (sint32)game_settings.sound_mode);
    shell_log_setting("sound_fx_volume", (sint32)game_settings.effects_volume);
    shell_log_setting("mission", (sint32)level_selection.mission);
    shell_log_setting("level", (sint32)level_selection.level);
    shell_log_setting("lives", (sint32)level_selection.lives);
    shell_log_setting("player_1_invert_y_axis", (sint32)game_settings.controls[0].invert_y);
    shell_log_setting("player_1_auto_aim", (sint32)game_settings.controls[0].auto_aim);
    shell_log_setting("player_1_vibration", (sint32)game_settings.controls[0].vibration);
    shell_log_setting("player_2_invert_y_axis", (sint32)game_settings.controls[1].invert_y);
    shell_log_setting("player_2_auto_aim", (sint32)game_settings.controls[1].auto_aim);
    shell_log_setting("player_2_vibration", (sint32)game_settings.controls[1].vibration);
    shell_log_setting("current_player", (sint32)game_settings.current_player);
    shell_log_setting("player_1_control_config", (sint32)game_settings.controls[0].layout);
    shell_log_setting("player_2_control_config", (sint32)game_settings.controls[1].layout);
    for (index = 0; index < sizeof(calibration) / sizeof(calibration[0]); ++index)
    {
        shell_log_setting(calibration[index].label, (sint32)*calibration[index].setting);
    }
#endif
}

static sint32 shell_remove_group_children(SHELL_GROUP *group)
{
    while (group->first_item) {
        if (shell_remove_group_item(group, group->first_item) < 0) return -4;
    }
    while (group->first_image) {
        if ((sint32)shell_remove_image(group, group->first_image) < 0) return -4;
    }
    while (group->first_widget) {
        if ((sint32)shell_remove_widget(group, group->first_widget) < 0) return -4;
    }
    return 0;
}

uint32 shell_remove_group(SHELL_GROUP *group)
{
    FUNCTION_MARKER(0x800496A0u, "SHELL.BIN");
    if (!group) return (uint32)-2;
    SCREEN_STATE *state = group->owner;
    if (shell_remove_group_children(group) < 0) return (uint32)-4;
    SHELL_IMAGE *image = group->single_image;
    if (image) {
        SHELL_TEXTURE_LIST *texture = image->texture;
        if (texture) shell_release_textures(texture);
        free(image);
    }
    SHELL_WIDGET *widget = group->single_widget;
    if (widget) {
        SHELL_MODEL *model = widget->model;
        if (model) shell_release_model(model);
        SHELL_TEXTURE_LIST *texture = widget->texture;
        if (texture) shell_release_textures(texture);
        texture = widget->second_texture;
        if (texture) shell_release_textures(texture);
        free(widget);
    }
    if (group->next) group->next->previous = group->previous;
    if (group->previous) group->previous->next = group->next;
    if (state->first_group == group) state->first_group = group->next;
    if (state->last_group == group) state->last_group = group->previous;
    if (state->selected == group) state->selected = NULL;
    if (state->title_selection == group) state->title_selection = NULL;
    free(group->single_item);
    free(group);
    --state->group_count;
    return 0;
}
