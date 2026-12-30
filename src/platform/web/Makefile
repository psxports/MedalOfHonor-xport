PROJECT_ROOT := $(abspath ../../..)
XPORT_ROOT := $(abspath $(PROJECT_ROOT)/../xport)
SHORT_NAME := MOH
FULL_NAME := Medal Of Honor
CONFIG ?= Release
USE_NET ?= 1

APP_DEFINES := -DWND_TITLE='"Medal Of Honor (xport)"' -DWND_WIDTH=960 -DWND_HEIGHT=720 -DFIELD_RATE=60 -DXPORT_NATIVE_CALLBACK_BOOTSTRAP=1 -DXPORT_NATIVE_VM=1 -DXPORT_NATIVE_VAB=1 -DXPORT_NATIVE_SEQUENCE=1 -DXPORT_LIBSND_GUEST_CALLBACKS=0 -DXPORT_NATIVE_GPU_CD=1 -DXPORT_SPU_VM_ACTIVE_MASK_PSYQ43=1 -DXPORT_SPU_SEQUENCE_TICK_PSYQ43=1 -DXPORT_SPU_SEQUENCE_LINEAR_VOLUME_PSYQ43=1 -DXPORT_GPU_RESET_PSYQ43=1 -DXPORT_GPU_DISP_ENV_PSYQ43=1 -DXPORT_CALLBACK_CONTEXT_PSYQ43=1 -DXPORT_CD_CW_REQUIRED_PARAMETERS=1
WEB_PACKAGER_FLAGS :=

APP_SOURCES := \
    $(PROJECT_ROOT)/src/lan.c \
    $(PROJECT_ROOT)/src/online.c \
    $(PROJECT_ROOT)/src/online_ui.c \
    $(PROJECT_ROOT)/src/actors.c \
    $(PROJECT_ROOT)/src/animation.c \
    $(PROJECT_ROOT)/src/arithmetic.c \
    $(PROJECT_ROOT)/src/assets.c \
    $(PROJECT_ROOT)/src/audio.c \
    $(PROJECT_ROOT)/src/callbacks.c \
    $(PROJECT_ROOT)/src/controls.c \
    $(PROJECT_ROOT)/src/diagnostics.c \
    $(PROJECT_ROOT)/src/effects.c \
    $(PROJECT_ROOT)/src/game_main.c \
    $(PROJECT_ROOT)/src/geometry.c \
    $(PROJECT_ROOT)/src/graphics.c \
    $(PROJECT_ROOT)/src/hd.c \
    $(PROJECT_ROOT)/src/heap.c \
    $(PROJECT_ROOT)/src/hud.c \
    $(PROJECT_ROOT)/src/level2p_actions.c \
    $(PROJECT_ROOT)/src/level2p_actors.c \
    $(PROJECT_ROOT)/src/level2p_animation.c \
    $(PROJECT_ROOT)/src/level2p_body.c \
    $(PROJECT_ROOT)/src/level2p_camera.c \
    $(PROJECT_ROOT)/src/level2p_collision.c \
    $(PROJECT_ROOT)/src/level2p_combat.c \
    $(PROJECT_ROOT)/src/level2p_contacts.c \
    $(PROJECT_ROOT)/src/level2p_controls.c \
    $(PROJECT_ROOT)/src/level2p_display.c \
    $(PROJECT_ROOT)/src/level2p_effects.c \
    $(PROJECT_ROOT)/src/level2p_explosions.c \
    $(PROJECT_ROOT)/src/level2p_hud.c \
    $(PROJECT_ROOT)/src/level2p_match.c \
    $(PROJECT_ROOT)/src/level2p_messages.c \
    $(PROJECT_ROOT)/src/level2p_models.c \
    $(PROJECT_ROOT)/src/level2p_movement.c \
    $(PROJECT_ROOT)/src/level2p_music.c \
    $(PROJECT_ROOT)/src/level2p_particles.c \
    $(PROJECT_ROOT)/src/level2p_parts.c \
    $(PROJECT_ROOT)/src/level2p_pickups.c \
    $(PROJECT_ROOT)/src/level2p_scene.c \
    $(PROJECT_ROOT)/src/level2p_steering.c \
    $(PROJECT_ROOT)/src/level2p_terrain.c \
    $(PROJECT_ROOT)/src/level2p_view.c \
    $(PROJECT_ROOT)/src/level2p_weapons.c \
    $(PROJECT_ROOT)/src/level2p_world.c \
    $(PROJECT_ROOT)/src/level_actions.c \
    $(PROJECT_ROOT)/src/level_actors.c \
    $(PROJECT_ROOT)/src/level_animation.c \
    $(PROJECT_ROOT)/src/level_body.c \
    $(PROJECT_ROOT)/src/level_camera.c \
    $(PROJECT_ROOT)/src/level_collision.c \
    $(PROJECT_ROOT)/src/level_combat.c \
    $(PROJECT_ROOT)/src/level_contacts.c \
    $(PROJECT_ROOT)/src/level_controls.c \
    $(PROJECT_ROOT)/src/level_display.c \
    $(PROJECT_ROOT)/src/level_effects.c \
    $(PROJECT_ROOT)/src/level_explosions.c \
    $(PROJECT_ROOT)/src/level_hud.c \
    $(PROJECT_ROOT)/src/level_messages.c \
    $(PROJECT_ROOT)/src/level_models.c \
    $(PROJECT_ROOT)/src/level_movement.c \
    $(PROJECT_ROOT)/src/level_music.c \
    $(PROJECT_ROOT)/src/level_part_hits.c \
    $(PROJECT_ROOT)/src/level_particles.c \
    $(PROJECT_ROOT)/src/level_parts.c \
    $(PROJECT_ROOT)/src/level_pickups.c \
    $(PROJECT_ROOT)/src/level_scene.c \
    $(PROJECT_ROOT)/src/level_steering.c \
    $(PROJECT_ROOT)/src/level_terrain.c \
    $(PROJECT_ROOT)/src/level_view.c \
    $(PROJECT_ROOT)/src/level_weapons.c \
    $(PROJECT_ROOT)/src/level_world.c \
    $(PROJECT_ROOT)/src/maps.c \
    $(PROJECT_ROOT)/src/models.c \
    $(PROJECT_ROOT)/src/regions.c \
    $(PROJECT_ROOT)/src/render.c \
    $(PROJECT_ROOT)/src/scripts.c \
    $(PROJECT_ROOT)/src/shell_archive.c \
    $(PROJECT_ROOT)/src/shell_audio.c \
    $(PROJECT_ROOT)/src/shell_calibration.c \
    $(PROJECT_ROOT)/src/shell_callbacks.c \
    $(PROJECT_ROOT)/src/shell_gallery.c \
    $(PROJECT_ROOT)/src/shell_input.c \
    $(PROJECT_ROOT)/src/shell_loading.c \
    $(PROJECT_ROOT)/src/shell_mission.c \
    $(PROJECT_ROOT)/src/shell_models.c \
    $(PROJECT_ROOT)/src/shell_options.c \
    $(PROJECT_ROOT)/src/shell_play.c \
    $(PROJECT_ROOT)/src/shell_postmission.c \
    $(PROJECT_ROOT)/src/shell_progress.c \
    $(PROJECT_ROOT)/src/shell_render.c \
    $(PROJECT_ROOT)/src/shell_screens.c \
    $(PROJECT_ROOT)/src/shell_secret.c \
    $(PROJECT_ROOT)/src/shell_session.c \
    $(PROJECT_ROOT)/src/shell_title.c \
    $(PROJECT_ROOT)/src/shell_video.c \
    $(PROJECT_ROOT)/src/sound.c \
    $(PROJECT_ROOT)/src/surfaces.c \
    $(PROJECT_ROOT)/src/terrain.c \
    $(PROJECT_ROOT)/src/transforms.c \
    $(PROJECT_ROOT)/src/triangles.c

WEB_EXCLUDE_FILES += DATA/SLUS_009.74 DATA/SHELL.BIN DATA/LEVEL.BIN DATA/LEVEL2P.BIN
WEB_EXCLUDE_FILES += DATA/DATA/SCR1/MLOAD.RSC DATA/DATA/SCR1/MSAVE.RSC
WEB_EXCLUDE_FILES += DATA/ZZZZ/DUMMY.DAT DATA/DATA/MSN1/LVL3/TSP0/LOG.BAK
WEB_EXCLUDE_FILES += DATA/**/*.VB

include $(XPORT_ROOT)/src/platform/web/Makefile

