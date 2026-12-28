#include "transforms.h"

#include <string.h>

#include "actors.h"
#include "diagnostics.h"
#include "models.h"
#include "render.h"

static void transform_model_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work, uint32 multiplayer);

uint32 motion_mag(uint32 value)
{
    FUNCTION_MARKER(0x8001DB60, "SLUS_009.74");
    return (sint32)value < 0 ? 0 - value : value;
}

void transform_point_with_flags(const SVECTOR *input, VECTOR *output, sint32 *flags)
{
    FUNCTION_MARKER(0x80016548, "SLUS_009.74");
    xport_gte_write_data(0, (uint16)input->vx | (uint32)(uint16)input->vy << 16);
    xport_gte_write_data(1, (uint16)input->vz | (uint32)(uint16)input->pad << 16);
    xport_gte_execute(0x480012);
    output->vx = xport_gte_read_data(25);
    output->vy = xport_gte_read_data(26);
    output->vz = xport_gte_read_data(27);
    *flags = xport_gte_read_control(31);
}

uint32 game_normalize_short_vector(const VECTOR *input, SVECTOR *output)
{
    FUNCTION_MARKER(0x800169FC, "SLUS_009.74");
    VECTOR vector = {input->vx, input->vy, input->vz, 0};
    game_bind_normalization();
    return VectorNormalS(&vector, output);
}

static sint16 *multiplayer_joint_matrix(const sint16 *quat, sint16 *matrix)
{
    uint32 a, b, x, y, z, w, doubled_x, doubled_y, doubled_w, column_x[3], column_y[3], quat_yz, matrix_zz;
    FUNCTION_MARKER(0x8001449C, "SLUS_009.74");
    x = quat[0];
    y = quat[1];
    z = quat[2];
    w = quat[3];
    xport_gte_write_control(0, w << 16 | x & 0xFFFF);
    quat_yz = y << 16 | z & 0xFFFF;
    xport_gte_write_control(1, quat_yz);
    xport_gte_write_control(3, quat_yz);
    xport_gte_write_control(2, (0 - z) & 0xFFFF | w << 16);
    xport_gte_write_control(4, 0 - x);
    doubled_x = x + x;
    doubled_w = w + w;
    doubled_y = y + y;
    xport_gte_write_data(0, doubled_w << 16 | doubled_x & 0xFFFF);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    column_x[0] = xport_gte_read_data(25);
    column_x[1] = xport_gte_read_data(26);
    column_x[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, doubled_y & 0xFFFF);
    xport_gte_write_data(1, doubled_w);
    xport_gte_execute(0x486012);
    matrix[0] = (sint16)(column_x[0] - 0x1000);
    matrix[3] = (sint16)column_x[1];
    matrix[6] = (sint16)column_x[2];
    column_y[0] = xport_gte_read_data(25);
    column_y[1] = xport_gte_read_data(26);
    column_y[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, (0 - doubled_y) << 16);
    xport_gte_write_data(1, doubled_x);
    xport_gte_execute(0x486012);
    matrix[1] = (sint16)column_y[0];
    matrix[4] = (sint16)(column_y[1] - 0x1000);
    matrix[7] = (sint16)column_y[2];
    matrix_zz = ((uint32)((sint32)(z * z) >> 12) << 1) + ((uint32)((sint32)(w * w) >> 12) << 1) - 0x1000u;
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    matrix[2] = (sint16)a;
    matrix[5] = (sint16)b;
    matrix[8] = (sint16)matrix_zz;
    return matrix;
}

void multiplayer_transform_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work)
{
    FUNCTION_MARKER(0x80014128, "SLUS_009.74");
    transform_model_joint(node, matrix, work, 1);
}

static sint16 *level_joint_matrix(const sint16 *quat, sint16 *matrix)
{
    uint32 a, b, x, y, z, w, doubled_x, doubled_y, doubled_w, column_x[3], column_y[3], quat_yz, matrix_zz;
    FUNCTION_MARKER(0x80013E58, "SLUS_009.74");
    x = quat[0];
    y = quat[1];
    z = quat[2];
    w = quat[3];
    xport_gte_write_control(0, w << 16 | x & 0xFFFF);
    quat_yz = y << 16 | z & 0xFFFF;
    xport_gte_write_control(1, quat_yz);
    xport_gte_write_control(3, quat_yz);
    xport_gte_write_control(2, (0 - z) & 0xFFFF | w << 16);
    xport_gte_write_control(4, 0 - x);
    doubled_x = x + x;
    doubled_w = w + w;
    doubled_y = y + y;
    xport_gte_write_data(0, doubled_w << 16 | doubled_x & 0xFFFF);
    xport_gte_write_data(1, 0);
    xport_gte_execute(0x486012);
    column_x[0] = xport_gte_read_data(25);
    column_x[1] = xport_gte_read_data(26);
    column_x[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, doubled_y & 0xFFFF);
    xport_gte_write_data(1, doubled_w);
    xport_gte_execute(0x486012);
    matrix[0] = (sint16)(column_x[0] - 0x1000);
    matrix[3] = (sint16)column_x[1];
    matrix[6] = (sint16)column_x[2];
    column_y[0] = xport_gte_read_data(25);
    column_y[1] = xport_gte_read_data(26);
    column_y[2] = xport_gte_read_data(27);
    xport_gte_write_data(0, (0 - doubled_y) << 16);
    xport_gte_write_data(1, doubled_x);
    xport_gte_execute(0x486012);
    matrix[1] = (sint16)column_y[0];
    matrix[4] = (sint16)(column_y[1] - 0x1000);
    matrix[7] = (sint16)column_y[2];
    matrix_zz = ((uint32)((sint32)(z * z) >> 12) << 1) + ((uint32)((sint32)(w * w) >> 12) << 1) - 0x1000u;
    a = xport_gte_read_data(25);
    b = xport_gte_read_data(26);
    matrix[2] = (sint16)a;
    matrix[5] = (sint16)b;
    matrix[8] = (sint16)matrix_zz;
    return matrix;
}

void level_transform_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work)
{
    FUNCTION_MARKER(0x80013AE4, "SLUS_009.74");
    transform_model_joint(node, matrix, work, 0);
}

static void transform_model_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work, uint32 multiplayer)
{
    MATRIX local;
    sint16 rot[9];
    uint32 id, axis, word, mag, high[3], low[3], product[3];
    uint32 input0, input1, input2, input3, input4, local0, local1, local2, local3, local4;
    uint32 translation[3], base_translation[3], t[3], count;
    MODEL_VERTEX *dst;
    uint32 idx, x, y, z;
    if (!node)
        runtime_error("Missing model skeleton", 0);
    id = node->idx;
    const MODEL_ROTATION *quaternions = work->playback->cur_pose;
    if (id > work->joint_limit || !quaternions)
        return;
    if (id >= MODEL_JOINT_LIMIT)
        runtime_error("Invalid skeleton joint", id);
    if (multiplayer)
        multiplayer_joint_matrix(quaternions[id].axis, rot);
    else
        level_joint_matrix(quaternions[id].axis, rot);
    memcpy(local.m, rot, sizeof(rot));
    for (axis = 0; axis < 3; ++axis)
    {
        word = (uint32)node->translation.axis[axis] << 19;
        if ((sint32)word < 0)
        {
            mag = 0 - word;
            high[axis] = 0 - (uint32)((sint32)mag >> 15);
            low[axis] = 0 - (mag & 0x7FFF);
        }
        else
        {
            high[axis] = (sint32)word >> 15;
            low[axis] = word & 0x7FFF;
        }
    }
    memcpy(&input0, (const uint8 *)matrix->m, sizeof(input0));
    memcpy(&input1, (const uint8 *)matrix->m + 4, sizeof(input1));
    xport_gte_write_data(9, high[0]);
    xport_gte_write_data(10, high[1]);
    xport_gte_write_data(11, high[2]);
    memcpy(&input2, (const uint8 *)matrix->m + 8, sizeof(input2));
    xport_gte_write_control(0, input0);
    xport_gte_write_control(1, input1);
    memcpy(&input3, (const uint8 *)matrix->m + 12, sizeof(input3));
    xport_gte_write_control(2, input2);
    input4 = (uint16)matrix->m[2][2];
    xport_gte_write_control(3, input3);
    xport_gte_write_control(4, input4);
    xport_gte_execute(0x41E012);
    product[0] = xport_gte_read_data(25);
    product[1] = xport_gte_read_data(26);
    product[2] = xport_gte_read_data(27);
    xport_gte_write_data(9, low[0]);
    xport_gte_write_data(10, low[1]);
    xport_gte_write_data(11, low[2]);
    xport_gte_execute(0x49E012);
    base_translation[0] = matrix->t[0];
    base_translation[1] = matrix->t[1];
    base_translation[2] = matrix->t[2];
    memcpy(&local0, (const uint8 *)local.m, sizeof(local0));
    t[0] = xport_gte_read_data(25);
    t[1] = xport_gte_read_data(26);
    t[2] = xport_gte_read_data(27);
    memcpy(&local1, (const uint8 *)local.m + 4, sizeof(local1));
    translation[0] = t[0] + (product[0] << 3) + base_translation[0];
    translation[1] = t[1] + (product[1] << 3) + base_translation[1];
    memcpy(&local2, (const uint8 *)local.m + 8, sizeof(local2));
    translation[2] = t[2] + (product[2] << 3) + base_translation[2];
    memcpy(&local3, (const uint8 *)local.m + 12, sizeof(local3));
    local4 = (uint16)local.m[2][2];
    xport_gte_write_control(5, (sint32)((translation[0] << 1) + 0x80000) >> 20);
    xport_gte_write_control(6, (sint32)((translation[1] << 1) + 0x80000) >> 20);
    xport_gte_write_control(7, (sint32)((translation[2] << 1) + 0x80000) >> 20);
    const MESH_VERTICES *mesh = work->playback->mesh_vertices;
    xport_gte_write_control(0, local0);
    xport_gte_write_control(1, local1);
    xport_gte_write_control(2, local2);
    xport_gte_write_control(3, local3);
    xport_gte_write_control(4, local4);
    local.t[0] = translation[0];
    if (id > work->grp_limit)
        return;
    local.t[1] = translation[1];
    local.t[2] = translation[2];
    if (id >= mesh->count)
        runtime_error("Invalid joint group", id);
    const MESH_GROUP *grp = &mesh->grps[id];
    count = grp->count;
    if (id >= 32 || count > 231 - work->count)
        XPORT_TODO;
    dst = work->vertices + work->count;
    work->grps[id] = dst;
    work->sizes[id] = count;
    work->count += count;
    idx = 0;
    while (idx != count)
    {
        xport_gte_write_data(0, grp->points[idx].xy);
        xport_gte_write_data(1, grp->points[idx].z_pad);
        xport_gte_execute(0x480012);
        x = xport_gte_read_data(25);
        y = xport_gte_read_data(26);
        z = xport_gte_read_data(27);
        dst[idx].xy = (uint16)x | (uint32)(uint16)y << 16;
        dst[idx].z = (uint16)z;
        ++idx;
    }
    const MODEL_JOINT *child = node->sibling;
    if (child)
    {
        if (multiplayer)
            multiplayer_transform_joint(child, matrix, work);
        else
            level_transform_joint(child, matrix, work);
    }
    child = node->child;
    if (child)
    {
        if (multiplayer)
            multiplayer_transform_joint(child, &local, work);
        else
            level_transform_joint(child, &local, work);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        work->playback->joint_pos[id].axis[axis] = (sint16)((sint32)((translation[axis] << 1) + 0x80000) >> 20);
    }
}
