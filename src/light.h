#ifndef LIGHT_H
#define LIGHT_H

#define Vector3All(val) (Vector3){ (val), (val), (val) }

typedef struct Light {
	Vector3 light_dir;
	RenderTexture2D shadow_map;
	int vp_loc;
	int bias_loc;
	int g_vp_loc;
	int g_bias_loc;
} Light;

RenderTexture2D create_shadow_map();

#endif
