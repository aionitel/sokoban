#ifndef STATE_H
#define STATE_H

#include "settings.h"

typedef enum EntityType {
	PLAYER = 0,
	EGG,
	GRASS
} EntityType;

typedef enum CameraMode {
	GAME = 0,
	FREE
} CameraMode;

typedef struct Entity {
	EntityType type;
	Vector3 world_pos;
	Vector3 rotation;

	Model model;
	Texture2D texture;
	ModelAnimation *animations;
	int current_index;
} Entity;

typedef struct Level {
	int entity_count;
	Vector2 grid_size;
	Vector3 light_dir;
	RenderTexture2D shadow_map;
	int vp_loc;
	int bias_loc;
	int g_vp_loc;
	int g_bias_loc;

	Entity entities[MAX_ENTITIES];
} Level;

typedef struct State {
	bool is_running;
	bool is_fullscreen;
	Vector2 monitor_size;

	Level level;

	Model tri_model;
	Model cube_model;
	Shader shader;
	Shader grass_shader;

	Model grass_model;
	Mesh grass_mesh;
	Texture2D grass_texture;
	Material grass_mat;

	Camera3D camera;
	CameraMode camera_mode;
} State;

extern State state;

#endif
