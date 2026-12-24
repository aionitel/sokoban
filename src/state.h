#ifndef STATE_H
#define STATE_H

#include "settings.h"
#include "light.h"
#include "physics.h"

typedef enum EntityType {
	PLAYER = 0,
	EGG
} EntityType;

typedef enum GameCameraMode {
	GAME = 0,
	FREE
} GameCameraMode;

typedef struct Entity {
	EntityType type;
	Vector3 start_pos;
	Vector3 world_pos;
	Vector3 rotation;
	float scale;

	Model model;
	Texture2D texture;
	ModelAnimation *animations;
	int current_index;

	bool started, moving, arrived;
	Vector3 last_player, start, target, pos, drawn, vel, side;
	float yaw, roll, flip, tip, tip_vel; // orientation is never reset, only added to
} Entity;

typedef struct Level {
	int entity_count;
	bool show_meshes;

	Vector2 grid_size;
	Vector3 light_dir;

	Model cube_model;
	Model grass_model;
	Texture2D mud_texture;

	Light light;
	Physics physics;

	Entity entities[MAX_ENTITIES];
} Level;

typedef struct State {
	bool is_running;
	bool is_fullscreen;
	Vector2 monitor_size;

	Level level;

	Camera3D camera;
	CameraMode camera_mode;
} State;

extern State state;

#endif
