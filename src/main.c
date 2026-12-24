#include "pch.h"
#include "state.h"
#include "settings.h"
#include "light.h"
#include "animation.h"
#include "physics.h"

#define Vector3All(val) (Vector3){ (val), (val), (val) }

static Shader grass_shader;

Mesh GenMeshGrass(float width, float height) {
    Mesh mesh = { 0 };

    mesh.vertexCount = 8;
    mesh.triangleCount = 4;

    mesh.vertices = MemAlloc(mesh.vertexCount * 3 * sizeof(float));
    mesh.texcoords = MemAlloc(mesh.vertexCount * 2 * sizeof(float));
    mesh.normals = MemAlloc(mesh.vertexCount * 3 * sizeof(float));
    mesh.indices = MemAlloc(mesh.triangleCount * 3 * sizeof(unsigned short));

    // Half-width of the grass clump's footprint.
    // Each quad runs diagonally through the XZ plane.
    float hw = width * 0.5f;

    // Quad 1: diagonal from (-X, -Z) to (+X, +Z)
    Vector3 vertices[8] = {
        { -hw, 0.0f, -hw },
        {  hw, 0.0f,  hw },
        {  hw, height, hw },
        { -hw, height, -hw },

        // Quad 2: diagonal from (+X, -Z) to (-X, +Z)
        {  hw, 0.0f, -hw },
        { -hw, 0.0f,  hw },
        { -hw, height, hw },
        {  hw, height, -hw }
    };

    // Texture coordinates: bottom-left, bottom-right,
    // top-right, top-left for each quad.
    Vector2 texcoords[8] = {
        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f },
        { 0.0f, 0.0f },

        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f },
        { 0.0f, 0.0f }
    };
    Vector3 normals[8] = {
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },

		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f }
	};

    for (int i = 0; i < 8; i++) {
        mesh.vertices[i * 3 + 0] = vertices[i].x;
        mesh.vertices[i * 3 + 1] = vertices[i].y;
        mesh.vertices[i * 3 + 2] = vertices[i].z;

        mesh.texcoords[i * 2 + 0] = texcoords[i].x;
        mesh.texcoords[i * 2 + 1] = texcoords[i].y;

        mesh.normals[i * 3 + 0] = normals[i].x;
        mesh.normals[i * 3 + 1] = normals[i].y;
        mesh.normals[i * 3 + 2] = normals[i].z;
    }

    // Two triangles per quad.
    unsigned short indices[12] = {
        0, 1, 2,
        0, 2, 3,

        4, 5, 6,
        4, 6, 7
    };

    for (int i = 0; i < 12; i++) {
        mesh.indices[i] = indices[i];
    }

    // Upload vertex data to the GPU.
    UploadMesh(&mesh, false);

    return mesh;
}

void DrawCubeTexture(Texture2D texture, Vector3 position, Vector3 rotation, float width, float height, float length) {
    const Color color = WHITE;

    // Set desired texture
    rlSetTexture(texture.id);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);

    rlPushMatrix();  // Save the current transformation matrix

        // Move cube to its position
        rlTranslatef(position.x, position.y, position.z);

        // Apply rotation (in degrees)
        rlRotatef(rotation.x, 1, 0, 0);  // Rotate around X-axis
        rlRotatef(rotation.y, 0, 1, 0);  // Rotate around Y-axis
        rlRotatef(rotation.z, 0, 0, 1);  // Rotate around Z-axis

        // Begin drawing the cube
        rlBegin(RL_QUADS);
        rlColor4ub(color.r, color.g, color.b, color.a);

        // Front Face
        rlNormal3f(0.0f, 0.0f, 1.0f);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2, -height/2, length/2);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f( width/2, -height/2, length/2);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f( width/2,  height/2, length/2);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f(-width/2,  height/2, length/2);

        // Back Face
        rlNormal3f(0.0f, 0.0f, -1.0f);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, -length/2);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2,  height/2, -length/2);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2,  height/2, -length/2);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f( width/2, -height/2, -length/2);

        // Top Face
        rlNormal3f(0.0f, 1.0f, 0.0f);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f(-width/2, height/2, -length/2);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2, height/2, length/2);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f( width/2, height/2, length/2);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f( width/2, height/2, -length/2);

        // Bottom Face
        rlNormal3f(0.0f, -1.0f, 0.0f);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2, -height/2, -length/2);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f( width/2, -height/2, -length/2);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f( width/2, -height/2, length/2);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2, length/2);

        // Right Face
        rlNormal3f(1.0f, 0.0f, 0.0f);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f(width/2, -height/2, -length/2);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f(width/2,  height/2, -length/2);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f(width/2,  height/2,  length/2);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f(width/2, -height/2,  length/2);

        // Left Face
        rlNormal3f(-1.0f, 0.0f, 0.0f);
        rlTexCoord2f(0.0f, 0.0f); rlVertex3f(-width/2, -height/2, -length/2);
        rlTexCoord2f(1.0f, 0.0f); rlVertex3f(-width/2, -height/2,  length/2);
        rlTexCoord2f(1.0f, 1.0f); rlVertex3f(-width/2,  height/2,  length/2);
        rlTexCoord2f(0.0f, 1.0f); rlVertex3f(-width/2,  height/2, -length/2);

        rlEnd();

    rlPopMatrix(); // Restore the previous transformation matrix
    rlSetTexture(0);
}

void print_vector2(Vector2 v) {
    printf("Vector2: { x: %.3f, y: %.3f }\n", v.x, v.y);
}

void print_vector3(Vector3 v) {
    printf("Vector3: { x: %.3f, y: %.3f, z: %.3f }\n", v.x, v.y, v.z);
}

static float lerp_angle(float start, float target, float progress) {
    float diff = target - start;
    // Normalize difference to [-180, 180] to prevent spinning the wrong way
    while (diff < -180.0f) diff += 360.0f;
    while (diff > 180.0f) diff -= 360.0f;
    return start + diff * progress;
}

int get_player_id(Level level) {
	for (int i = 0; i < level.entity_count; i++) {
		if (level.entities[i].type == PLAYER) return i;
	}
}

int get_entity_id(Level level, EntityType type) {
	for (int i = 0; i < level.entity_count; i++) {
		if (level.entities[i].type == type) return i;
	}
}

static Camera3D create_camera(Level level) {
	const float camera_distance = 5.0f;
	const float camera_height = 7.0f;

 	Camera3D camera = { 0 };
    camera.target = (Vector3){level.grid_size.x / 2 - 0.5, 0.5f, level.grid_size.y / 2};
	camera.position = (Vector3){
		camera.target.x,
		camera_height,
		camera.target.z + camera_distance
	};
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

	return camera;
}

static Texture2D load_low_res(const char *file, int size) {
	Image img = LoadImage(file);
	ImageResize(&img, size, size);      // smooth; use ImageResizeNN for harsher pixels
	Texture2D tex = LoadTextureFromImage(img);
	UnloadImage(img);                   // the texture is already on the GPU
	SetTextureFilter(tex, TEXTURE_FILTER_POINT);  // keeps pixels crisp
	return tex;
}

static Vector3 random_tile_rotation() {
	const float angles[3] = { 90.0f, -90.0f, 180.0f };
	return (Vector3){ 0.0f, angles[GetRandomValue(0, 2)], 0.0f };  // degrees
}

static void draw_tile(float x, float z, Model cube_model, Model grass_model, Texture2D mud_texture) {
	const Color outline_color = LIME;
	const Color tile_color = DARKGREEN;
	const Color grass_color = GREEN;

	DrawCubeTexture(
		mud_texture,
		(Vector3){ 
			x * TILE_SIZE,
			-0.05f,
			z * TILE_SIZE
		},
		Vector3Zero(),
		1, 0.01, 1
	);
		
		/*
	DrawModel(
		cube_model,
		(Vector3){ 
			x * TILE_SIZE,
			-0.05f,
			z * TILE_SIZE
		},
		0.99f, tile_color
	);
	*/

	int seed = (int)((int)x * 73856093 ^ (int)z * 19349663);
	
	// Draw a few spaced-out blades per tile (e.g., 4 blades)
	int blade_count = 50;
	float half_size = TILE_SIZE * 0.5;

	for (int i = 0; i < blade_count; i++) {
		// Simple LCG pseudo-random generator based on seed and index
		seed = seed * 1103515245 + 12345;
		float rx = ((float)((seed >> 16) & 0x7FFF) / 32767.0f) * (half_size * 2.0f) - half_size;
		
		seed = seed * 1103515245 + 12345;
		float rz = ((float)((seed >> 16) & 0x7FFF) / 32767.0f) * (half_size * 2.0f) - half_size;

		// Center position of this grass blade on the tile (sitting on top of the cube at y = -0.05f)
		float cx = (x * TILE_SIZE) + rx;
		float cy = 0.0f;
		float cz = (z * TILE_SIZE) + rz;

/*
		rlDisableBackfaceCulling();
		rlDisableDepthMask();
			DrawModel(
				grass_model,
				(Vector3){cx, cy, cz},
				0.2,
				WHITE
			);
		rlEnableDepthMask();
		rlEnableBackfaceCulling();
		*/
	}
}

static void player_movement(Level *level, Camera3D camera, GameCameraMode camera_mode) {
    static bool is_moving = false;
    static Vector3 start_pos = { 0 };
    static Vector3 target_pos = { 0 };
    static float start_rot_y = 0.0f;
    static float target_rot_y = 0.0f;
    static float move_progress = 0.0f;
    
    static int current_key = 0; 
    const float move_speed = 4.0f; 

	int id = get_player_id(*level);
	Vector3 *pos = &level->entities[id].world_pos;
	float *rot = &level->entities[id].rotation.y;
	int *index = &level->entities[id].current_index;

    if (is_moving) {
		*index = 11;

        move_progress += GetFrameTime() * move_speed;

        if (move_progress >= 1.0f) {
            *pos = target_pos;
			*rot = target_rot_y; // Snap to final exact rotation.
            is_moving = false;
            move_progress = 0.0f;
        } else {
            // Interpolate position
            pos->x = start_pos.x + (target_pos.x - start_pos.x) * move_progress;
            pos->y = start_pos.y + (target_pos.y - start_pos.y) * move_progress;
            pos->z = start_pos.z + (target_pos.z - start_pos.z) * move_progress;

            // Interpolate rotation smoothly
            *rot = lerp_angle(start_rot_y, target_rot_y, move_progress);
        }
    } else {
		*index = 6;
	}
    
    if (!is_moving) {
        const int cam_keys[4] = { KEY_I, KEY_K, KEY_J, KEY_L };
        const int game_keys[4] = { KEY_W, KEY_S, KEY_A, KEY_D };
		const int *keys;
		if (camera_mode) keys = cam_keys;
		else keys = game_keys;

        Vector3 dirs[] = {
            { 0, 0, -1 }, // KEY_I
            { 0, 0,  1 }, // KEY_K
            { -1, 0, 0 }, // KEY_J
            {  1, 0, 0 }  // KEY_L
        };
        float target_rots[] = { 180, 0, -90, 90 };

        int pressed_index = -1;

        // 1. Check for a fresh tap
        for (int i = 0; i < 4; i++) {
            if (IsKeyPressed(keys[i])) {
                pressed_index = i;
                current_key = keys[i];
                break;
            }
        }

        // 2. Check for a continued hold
        if (pressed_index == -1 && current_key != 0) {
            if (IsKeyDown(current_key)) {
                for (int i = 0; i < 4; i++) {
                    if (keys[i] == current_key) {
                        pressed_index = i;
                        break;
                    }
                }
            } else {
                current_key = 0;
            }
        }

        if (pressed_index != -1) {
            start_pos = *pos;
            target_pos = (Vector3){ pos->x + dirs[pressed_index].x, 
                                    pos->y + dirs[pressed_index].y, 
                                    pos->z + dirs[pressed_index].z };
            
			if (target_pos.x < 0.0f) return;
			if (target_pos.z < 0.0f) return;
			if (target_pos.x > level->grid_size.x - 1) return;
			if (target_pos.z > level->grid_size.y - 1) return;

            start_rot_y = *rot;
            target_rot_y = target_rots[pressed_index];
            
            is_moving = true;
            move_progress = 0.0f;
        }
    }
}

void load_level(Level *level, const char *level_name) {
	// OPEN FILE PROPERLY.
	char data[100];
	char filename[64];
	snprintf(filename, sizeof(filename), "res/levels/%s.txt", level_name);
	FILE *f = fopen(filename, "r");
	if (f == NULL) printf("Could not open file.\n");
	else printf("FILE OPENED - %s\n", filename);

	int x = 0;
	int y = 0;
	Vector2 player_pos = Vector2Zero();
	Vector2 egg_pos = Vector2Zero();
	while (fgets(data, sizeof(data), f) != NULL) {
		size_t len = strlen(data);
		if (len > 0) x = (int)(len - 1);
		
		for (int i = 0; data[i] != '\0'; i++) {
			char c = data[i];
			if (c == '@') {
				int count = level->entity_count;
				level->entities[count].type = PLAYER;
				level->entities[count].start_pos.x = i;
				level->entities[count].start_pos.z = y;
				level->entities[count].world_pos.x = i;
				level->entities[count].world_pos.z = y;
				level->entities[count].scale = 0.55f;

				level->entity_count++;
			} else if (c == '$') {
				int count = level->entity_count;
				level->entities[count].type = EGG;
				level->entities[count].start_pos.x = i;
				level->entities[count].start_pos.y = 0.15f;
				level->entities[count].start_pos.z = y;
				level->entities[count].world_pos.x = i;
				level->entities[count].world_pos.y = 0.15f;
				level->entities[count].world_pos.z = y;
				level->entities[count].scale = 0.3f;

				level->entity_count++;
			}
		}

		y++;
	}

	level->grid_size.x = x;
	level->grid_size.y = y;

	fclose(f);
}

static void init_entities(State *state) {
	Shader shader = LoadShader("res/shaders/light.vs", "res/shaders/toon.fs");
	//Shader shader = LoadShader(0, 0);
	assert(IsShaderReady(shader));
	state->level.light.shader = shader;

	Model cube_model = LoadModelFromMesh(GenMeshCube(TILE_SIZE - 0.0, 0.1f, TILE_SIZE - 0.0));
	for (int i = 0; i < cube_model.materialCount; i++) {
		cube_model.materials[i].shader = shader;
	}
	state->level.cube_model = cube_model;

	state->level.light_dir = Vector3Normalize((Vector3){0.3f, 1.0f, 0.7f});
	int light_loc = GetShaderLocation(shader, "light_dir");
	SetShaderValue(shader, light_loc, &state->level.light_dir, SHADER_UNIFORM_VEC3);

	// Grass billboard texture.
	Texture2D grass = LoadTexture("res/grass.png");
	//assert(IsTextureReady(grass));

	Mesh grass_mesh = GenMeshGrass(1.0f, 1.3f);
	Model grass_model = LoadModelFromMesh(grass_mesh);
	grass_shader = LoadShader("res/shaders/grass.vs", "res/shaders/grass.fs");
	//assert(IsShaderReady(grass_shader));
	state->level.light.grass_shader = grass_shader;
	SetShaderValue(grass_shader, GetShaderLocation(grass_shader, "light_dir"), &state->level.light_dir, SHADER_UNIFORM_VEC3);

	for (int i = 0; i < grass_model.materialCount; i++) {
		grass_model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = grass;
		grass_model.materials[i].shader = grass_shader;
	}
	state->level.grass_model = grass_model;

	Texture2D mud_t = LoadTexture("res/mud.png");
	assert(IsTextureReady(mud_t));
	/*
	for (int i = 0; i < mud_t.materialCount; i++) {
		//mud_t.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture = mud;
		mud_t.materials[i].shader = mud_shader;
	}
	*/
	state->level.mud_texture = mud_t;

	for (int i = 0; i < state->level.entity_count; i++) {
		Entity *e = &state->level.entities[i];

		if (e->type == PLAYER) {
			const char *model_path = "res/chicken/chicken_mat.glb";
			Model model = LoadModel(model_path);
			assert(IsModelReady(model));
			const Color orange = (Color){255, 130, 0, 255};
			model.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = GOLD;
			model.materials[1].maps[MATERIAL_MAP_DIFFUSE].color = orange;
			model.materials[2].maps[MATERIAL_MAP_DIFFUSE].color = orange;
			model.materials[3].maps[MATERIAL_MAP_DIFFUSE].color = BLACK;
			model.materials[4].maps[MATERIAL_MAP_DIFFUSE].color = RED;

			int anim_count = 0;
			ModelAnimation *animations = LoadModelAnimations(model_path, &anim_count);
			assert(IsModelAnimationValid(model, *animations));
			for (int i = 0; i < anim_count; i++) {
				printf("ANIM %s\n", animations[i].name);
			}
			for (int i = 0; i < model.materialCount; i++) {
				model.materials[i].shader = shader;
			}

			e->model = model;
			e->animations = animations;
			e->current_index = 6; // Idle animation to start.
		} else if (e->type == EGG) {
			const char *egg_model_path = "res/egg/egg.obj";
			const char *egg_texture_path = "res/egg/egg.png";
			Model egg_model = LoadModel(egg_model_path);
			assert(IsModelReady(egg_model));
			Texture2D egg_texture = LoadTexture(egg_texture_path);
			assert(IsTextureReady(egg_texture));

			for (int i = 0; i < egg_model.materialCount; i++) {
				egg_model.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture = egg_texture;
				egg_model.materials[i].shader = shader;
			}

			Entity *egg = &state->level.entities[i];
			egg->model = egg_model;
		}
	}
}

static void init(State *state) {
	state->is_running = true;
	printf("RAYLIB VERSION %s\n", RAYLIB_VERSION);
	SetConfigFlags(0);
	SetTraceLogLevel(LOG_NONE);
	//SetConfigFlags(FLAG_MSAA_4X_HINT);

	InitWindow(WIDTH, HEIGHT, "Sokoban");
	DisableCursor();
	SetTargetFPS(FPS);

	int monitor = GetCurrentMonitor();
	int monitor_width = GetMonitorWidth(monitor);
	int monitor_height = GetMonitorHeight(monitor);
	state->monitor_size.x = monitor_width;
	state->monitor_size.y = monitor_height;
	
	load_level(&state->level, "test");
	state->camera = create_camera(state->level);
	init_entities(state);
	init_light(&state->level.light);
}

void update_camera(Camera3D *camera) {
	const float moveSpeed = 5.0f;
	const float turnSpeed = 0.005f;

	Vector2 mouseDelta = GetMouseDelta();
	
	// Yaw (rotate around World Up vector)
	// We rotate the camera's target around its position
	Vector3 viewDir = Vector3Subtract(camera->target, camera->position);
	
	// Pitch (rotate up/down based on right vector)
	// To keep it simple, we adjust camera angles or rotate vectors directly.
	// Here we use standard Raylib vector rotation or vector math.
	
	// Simple rotation approach using Raylib's Vector3RotateByAxisAngle
	Vector3 up = camera->up;
	
	// Yaw rotation
	viewDir = Vector3RotateByAxisAngle(viewDir, up, -mouseDelta.x * turnSpeed);
	
	// Pitch rotation (rotate around camera's local right vector)
	Vector3 right_cam = Vector3Normalize(Vector3CrossProduct(viewDir, up));
	viewDir = Vector3RotateByAxisAngle(viewDir, right_cam, -mouseDelta.y * turnSpeed);
	
	// Update target based on new view direction
	camera->target = Vector3Add(camera->position, viewDir);

    // 2. Handle Movement (WASD + QE for up/down)
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera->target, camera->position));
    // Flatten forward vector onto the XZ plane so looking down doesn't make you walk into the floor
    forward.y = 0.0f;
    forward = Vector3Normalize(forward);

    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera->up));

    float dt = GetFrameTime();
    float currentSpeed = moveSpeed * dt;

    // Movement inputs
    if (IsKeyDown(KEY_W)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(forward, currentSpeed));
        camera->target = Vector3Add(camera->target, Vector3Scale(forward, currentSpeed));
    }
    if (IsKeyDown(KEY_S)) {
        camera->position = Vector3Subtract(camera->position, Vector3Scale(forward, currentSpeed));
        camera->target = Vector3Subtract(camera->target, Vector3Scale(forward, currentSpeed));
    }
    if (IsKeyDown(KEY_D)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(right, currentSpeed));
        camera->target = Vector3Add(camera->target, Vector3Scale(right, currentSpeed));
    }
    if (IsKeyDown(KEY_A)) {
        camera->position = Vector3Subtract(camera->position, Vector3Scale(right, currentSpeed));
        camera->target = Vector3Subtract(camera->target, Vector3Scale(right, currentSpeed));
    }
    // Elevation (Space to go up, Left Ctrl to go down)
    if (IsKeyDown(KEY_SPACE)) {
        camera->position.y += currentSpeed;
        camera->target.y += currentSpeed;
    }
    if (IsKeyDown(KEY_LEFT_CONTROL)) {
        camera->position.y -= currentSpeed;
        camera->target.y -= currentSpeed;
    }
}

static void update(State *state) {
	SetWindowTitle(TextFormat("Sokoban | %d FPS", GetFPS()));

	if (IsKeyPressed(KEY_ESCAPE)) state->is_running = false;
	if (IsKeyPressed(KEY_C)) {
		state->camera_mode = !state->camera_mode;
		Camera3D new_cam = create_camera(state->level);
		state->camera = new_cam;
	}
	if (IsKeyPressed(KEY_F)) {
		state->is_fullscreen = !state->is_fullscreen;
	}
	if (state->is_fullscreen) {
		SetWindowSize(state->monitor_size.x, state->monitor_size.y);
		SetWindowPosition(0, 0);
	} else {
		SetWindowSize(WIDTH, HEIGHT);
		SetWindowPosition((state->monitor_size.x - WIDTH) / 2, (state->monitor_size.y - HEIGHT) / 2);
	}
	if (IsKeyPressed(KEY_M)) state->level.show_meshes = !state->level.show_meshes;
	if (IsKeyPressed(KEY_R)) {
		for (int i = 0; i < state->level.entity_count; i++) {
			state->level.entities[i].world_pos = state->level.entities[i].start_pos;

			state->level.entities[i].rotation = Vector3Zero();
		}
	}

	if (state->camera_mode) update_camera(&state->camera);

	int player_id = get_player_id(state->level);
	player_movement(&state->level, state->camera, state->camera_mode);
	player_animation(&state->level.entities[player_id]);

	update_light(&state->level.light, &state->level);
	update_physics(&state->level);
}

void draw(Level level) {
	for (int i = 0; i < level.entity_count; i++) {
		Entity *e = &level.entities[i];

		if (e->type == PLAYER) {
			DrawModelEx(
				e->model,
				e->world_pos,
				(Vector3){0.0f, 1.0f, 0.0f},
				e->rotation.y,
				Vector3All(e->scale),
				WHITE
			);
		} else {
			DrawModel(e->model, Vector3Zero(), 1.0f, WHITE);
		}

		if (level.show_meshes) {
			const Color mesh_color = PURPLE;

			if (e->type == PLAYER) {
				DrawModelWiresEx(
					e->model,
					e->world_pos,
					(Vector3){0.0f, 1.0f, 0.0f},
					e->rotation.y,
					Vector3All(e->scale),
					mesh_color
				);
			} else {
				DrawModelWires(e->model, Vector3Zero(), 1.0f, mesh_color);
			}
		}
	}
	for (int x = 0; x < level.grid_size.x; x++) {
		for (int z = 0; z < level.grid_size.y; z++) {
			//draw_tile(x, z, level.cube_model, level.grass_model, level.mud_texture);
		}
	}
}

int main() {
	State state = { 0 };
	init(&state);

	while (state.is_running) {
		update(&state);

		BeginDrawing();
			ClearBackground(BLACK);

			rlActiveTextureSlot(SHADOW_SLOT);
			rlEnableTexture(state.level.light.shadow_map.depth.id);
			rlActiveTextureSlot(0);

			BeginMode3D(state.camera);
				draw(state.level);

				BeginShaderMode(state.level.light.shader);
        			SetShaderValueMatrix(state.level.light.shader, GetShaderLocation(state.level.light.shader, "matModel"), MatrixIdentity());
        			SetShaderValueMatrix(state.level.light.shader, GetShaderLocation(state.level.light.shader, "matNormal"), MatrixIdentity());

	Level level = state.level;
	for (int x = 0; x < level.grid_size.x; x++) {
		for (int z = 0; z < level.grid_size.y; z++) {
			draw_tile(x, z, level.cube_model, level.grass_model, level.mud_texture);
		}
	}

				EndShaderMode();
			EndMode3D();
		EndDrawing();
	}

	CloseWindow();
	return 0;
}
