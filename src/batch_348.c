#include <string.h>
#include "batch.h"

void sub_8008B860(uint32 object)
{
    MATRIX first = {0}, scene;
    uint32 state, prepared, axis, value, rotation[3], scene_words[8], matrix_words[8];
    uint32 x, y, z;
    FUNCTION_MARKER(0x8008B860, "LEVEL2P.BIN");
    uint32 handle, selected;
    state = r_u32(object + 0x388);
    handle = r_u32(state + 0xA0);
    selected = handle ? r_u32(0x80099460 + (handle & 0xFFFF) * 4) : 0;
    state = r_u32(selected + 0x388);
    prepared = !(r_u32(state + 0x9C) & 0x1800);
    if (prepared) {
        for (axis = 0; axis < 3; ++axis) {
            value = r_u32(object + 0x228 + axis * 4);
            value += r_u32(object + 0x240 + axis * 4);
            rotation[axis] = value & 0xFFFFFFF;
        }
        level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &first);
    }
    for (axis = 0; axis < 8; ++axis)
        scene_words[axis] = r_u32(0x80098B50 + axis * 4);
    memcpy(&scene, scene_words, sizeof(scene_words));
    for (axis = 0; axis < 6; ++axis)
        scene.m[axis / 3][axis % 3] = (sint16)((sint32)scene.m[axis / 3][axis % 3] * 3);
    /* legacy repair: take alternate translation from the published scene camera */
    for (axis = 5; axis < 8; ++axis)
        scene_words[axis] *= 3;
    memcpy(scene.t, scene_words + 5, sizeof(scene.t));
    if (r_u32(state + 0x9C) & 0x1800) {
        memcpy(matrix_words, &scene, sizeof(matrix_words));
    } else {
        if (!prepared) {
            /* legacy repair: build a missing first matrix when the fresh flag selects it */
            for (axis = 0; axis < 3; ++axis) {
                value = r_u32(object + 0x228 + axis * 4);
                value += r_u32(object + 0x240 + axis * 4);
                rotation[axis] = value & 0xFFFFFFF;
            }
            level_scaled_matrix_inputs_native(object + 0x20C, rotation, object + 0x270, &first);
        }
        first.t[1] = 0; first.t[2] = 0; first.t[0] = 0;
        MulMatrix2(&scene, &first);
        memcpy(matrix_words, &first, sizeof(matrix_words));
    }
    x = matrix_words[0]; y = matrix_words[1];
    xport_gte_write_control(0, x); xport_gte_write_control(1, y);
    x = matrix_words[2]; y = matrix_words[3]; z = matrix_words[4];
    xport_gte_write_control(2, x); xport_gte_write_control(3, y); xport_gte_write_control(4, z);
    x = matrix_words[5]; y = matrix_words[6];
    xport_gte_write_control(5, x); z = matrix_words[7];
    xport_gte_write_control(6, y); xport_gte_write_control(7, z);
}
