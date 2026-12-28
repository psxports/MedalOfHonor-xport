#ifndef MOH_TRANSFORMS_H
#define MOH_TRANSFORMS_H

#include "psx.h"
#include "models.h"
#include "render.h"

uint32 motion_mag(uint32 value);
void transform_point_with_flags(const SVECTOR *input, VECTOR *output, sint32 *flags);
uint32 game_normalize_short_vector(const VECTOR *input, SVECTOR *output);
void multiplayer_transform_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work);
void level_transform_joint(const MODEL_JOINT *node, const MATRIX *matrix, MODEL_WORK *work);

#endif
