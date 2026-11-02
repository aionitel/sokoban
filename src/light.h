#ifndef LIGHT_H
#define LIGHT_H

#include "state.h"

#define Vector3All(val) (Vector3){ (val), (val), (val) }

RenderTexture2D create_shadow_map();
void init_light(Light *light);
void update_light(Light *light, Level *level);

#endif
