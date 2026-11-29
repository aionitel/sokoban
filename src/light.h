#ifndef LIGHT_H
#define LIGHT_H

typedef struct Level Level;

#define Vector3All(val) (Vector3){ (val), (val), (val) }

typedef struct Level Level;

typedef struct Light {
	Vector3 light_dir;
	RenderTexture2D shadow_map;

	int vp_loc;
	int bias_loc;
	int g_vp_loc;
	int g_bias_loc;

	Shader shader;
	Shader grass_shader;
} Light;

RenderTexture2D create_shadow_map();
void init_light(Light *light);
void update_light(Light *light, Level *level);
void draw(Level level);

#endif
