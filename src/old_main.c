#include "pch.h"
#include "state.h"
#include "settings.h"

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

static Camera3D create_camera() {
	Level level = state.level;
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

void draw_tile(float x, float z) {
	const Color outline_color = LIME;
	const Color tile_color = DARKGREEN;
	const Color grass_color = GREEN;

	//DrawCubeWires(
		//(Vector3){ 
			//x * TILE_SIZE,
			//-0.1f, 
			//z * TILE_SIZE
		//},
		//TILE_SIZE, 0.1f, TILE_SIZE, outline_color
	//);
	//DrawSphere((Vector3){x, -0.1f, z}, 0.1f, RED);

	DrawModel(
		state.cube_model,
		(Vector3){ 
			x * TILE_SIZE,
			-0.05f,
			z * TILE_SIZE
		},
		1.0f, tile_color
	);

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
		float cz = (z * TILE_SIZE) + rz;
		float cy = -0.1;

		rlDisableBackfaceCulling();
		rlDisableDepthMask();
			DrawModel(
				state.grass_model,
				(Vector3){cx, cy, cz},
				0.2,
				WHITE
			);
		rlEnableDepthMask();
		rlEnableBackfaceCulling();

		const Matrix m = MatrixIdentity();
		//DrawMeshInstanced(state.grass_mesh, state.grass_mat, &m, 1);
	}
}

static void player_movement(Camera3D camera, Vector3 *pos, float *rot, int *index, CameraMode camera_mode) {
    static bool is_moving = false;
    static Vector3 start_pos = { 0 };
    static Vector3 target_pos = { 0 };
    static float start_rot_y = 0.0f;
    static float target_rot_y = 0.0f;
    static float move_progress = 0.0f;
    
    static int current_key = 0; 
    const float move_speed = 4.0f; 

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
			if (target_pos.x > state.level.grid_size.x - 1) return;
			if (target_pos.z > state.level.grid_size.y - 1) return;

            start_rot_y = *rot;
            target_rot_y = target_rots[pressed_index];
            
            is_moving = true;
            move_progress = 0.0f;
        }
    }
}

void load_level(const char *level_name) {
	state.level = (Level){ 0 };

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
		y++;
		size_t len = strlen(data);
		if (len > 0) x = (int)(len - 1);
		
		for (int i = 0; data[i] != '\0'; i++) {
			char c = data[i];
			if (c == '$') {
				egg_pos.x = i;
				egg_pos.y = y;
			} else if (c == '@') {
				player_pos.x = i;
				player_pos.y = y - 1;
			}
		}
	}

	Level level = { 0 };
	level.grid_size.x = x;
	level.grid_size.y = y;

	level.entities[0].type = PLAYER;
	level.entities[0].world_pos.x = player_pos.x;
	level.entities[0].world_pos.z = player_pos.y;

	level.entities[1].type = EGG;

	state.level = level;

	fclose(f);
}

static void init_entities() {
	Entity *e = &state.level.entities[0];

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

	Shader shader = LoadShader("res/shaders/light.vs", "res/shaders/light.fs");
	assert(IsShaderReady(shader));
	state.shader = shader;
	for (int i = 0; i < model.materialCount; i++) {
		model.materials[i].shader = shader;
	}

	e->model = model;
	e->animations = animations;
	e->current_index = 6; // Idle animation to start.
	state.level.entity_count++;

	Model tri_model = LoadModelFromMesh(GenMeshCone(0.3, 2.0, 3));
	for (int i = 0; i < tri_model.materialCount; i++) {
		tri_model.materials[i].shader = shader;
	}
	state.tri_model = tri_model;
	Model cube_model = LoadModelFromMesh(GenMeshCube(TILE_SIZE - 0.0, 0.1f, TILE_SIZE - 0.0));
	for (int i = 0; i < cube_model.materialCount; i++) {
		cube_model.materials[i].shader = shader;
	}
	state.cube_model = cube_model;

	state.level.light_dir = Vector3Normalize((Vector3){-0.5f, 1.0f, 0.3f});
	print_vector3(state.level.light_dir);
	int light_loc = GetShaderLocation(shader, "light_dir");
	SetShaderValue(shader, light_loc, &state.level.light_dir, SHADER_UNIFORM_VEC3);

	// Grass billboard texture.
	Texture2D grass = LoadTexture("res/grass.png");
	assert(IsTextureReady(grass));

	Mesh grass_mesh = GenMeshGrass(1.0f, 1.5f);
	Model grass_model = LoadModelFromMesh(grass_mesh);
	Shader grass_shader = LoadShader("res/shaders/grass.vs", "res/shaders/grass.fs");
	assert(IsShaderReady(grass_shader));
	SetShaderValue(grass_shader, GetShaderLocation(grass_shader, "light_dir"), &state.level.light_dir, SHADER_UNIFORM_VEC3);

	for (int i = 0; i < grass_model.materialCount; i++) {
		grass_model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = grass;
		grass_model.materials[i].shader = grass_shader;
	}
	state.grass_model = grass_model;
	state.grass_mesh = grass_mesh;
	state.grass_texture = grass;

	Material mat = LoadMaterialDefault();
	mat.maps[MATERIAL_MAP_DIFFUSE].texture = grass;
	state.grass_mat = mat;
}

static void init() {
	state.is_running = true;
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
	state.monitor_size.x = monitor_width;
	state.monitor_size.y = monitor_height;
	
	load_level("test");
	state.camera = create_camera();
	init_entities();
}

RenderTexture2D create_shadow_map() {
    RenderTexture2D target = { 0 };

    target.id = rlLoadFramebuffer();
    target.texture.width = SHADOWMAP_RES;   // BeginTextureMode uses this for the viewport
    target.texture.height = SHADOWMAP_RES;

    if (target.id > 0) {
        rlEnableFramebuffer(target.id);

        // Depth-only attachment (no color attachment needed)
        target.depth.id = rlLoadTextureDepth(SHADOWMAP_RES, SHADOWMAP_RES, false);
        target.depth.width = SHADOWMAP_RES;
        target.depth.height = SHADOWMAP_RES;
        target.depth.format = 19;
        target.depth.mipmaps = 1;

        rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
        if (!rlFramebufferComplete(target.id)) printf("Shadowmap FBO incomplete\n");

        rlDisableFramebuffer();
    }

    return target;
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

static void update() {
	SetWindowTitle(TextFormat("Sokoban | %d FPS", GetFPS()));

	if (IsKeyPressed(KEY_ESCAPE)) state.is_running = false;
	if (IsKeyPressed(KEY_C)) {
		state.camera_mode = !state.camera_mode;
		Camera3D new_cam = create_camera();
		state.camera = new_cam;
	}
	if (IsKeyPressed(KEY_F)) {
		state.is_fullscreen = !state.is_fullscreen;
	}
	if (state.is_fullscreen) {
		SetWindowSize(state.monitor_size.x, state.monitor_size.y);
		SetWindowPosition(0, 0);
	} else {
		SetWindowSize(WIDTH, HEIGHT);
		SetWindowPosition((state.monitor_size.x - WIDTH) / 2, (state.monitor_size.y - HEIGHT) / 2);
	}

	if (state.camera_mode) update_camera(&state.camera);

	Entity *player = &state.level.entities[0];
	Vector3 rot = { 0 };

	player_movement(state.camera, &player->world_pos, &player->rotation.y, &player->current_index, state.camera_mode);
	player_animation(
		&state.level.entities[0].model, 
		state.level.entities[0].animations, 
		state.level.entities[0].current_index
	);
}

void draw() {
	for (int i = 0; i < state.level.entity_count; i++) {
		Entity *e = &state.level.entities[i];
		if (e->type == GRASS) {
			//DrawCube();
			//continue;
		}

		DrawModelEx(
			e->model,
			e->world_pos,
			(Vector3){0.0f, 1.0f, 0.0f},
			e->rotation.y,
			Vector3All(0.55f),
			WHITE
		);
	}
	for (int x = 0; x < state.level.grid_size.x; x++) {
		for (int z = 0; z < state.level.grid_size.y; z++) {
			draw_tile(x, z);
		}
	}
}

#define SHADOW_SLOT 10

static float shadow_depth_range = 1.0f;

// Shadow casters only (no grass).
static void draw_shadow_casters() {
	for (int i = 0; i < state.level.entity_count; i++) {
		Entity *e = &state.level.entities[i];
		DrawModelEx(
			e->model,
			e->world_pos,
			(Vector3){0.0f, 1.0f, 0.0f},
			e->rotation.y,
			Vector3All(0.55f),
			WHITE
		);
	}
	for (int x = 0; x < state.level.grid_size.x; x++) {
		for (int z = 0; z < state.level.grid_size.y; z++) {
			DrawModel(
				state.cube_model,
				(Vector3){ x * TILE_SIZE, -0.05f, z * TILE_SIZE },
				1.0f, DARKGREEN
			);
		}
	}
}

Matrix shadow_pass() {
	// The depth texture is bound for sampling during the main pass. Unbind it
	// so we never read from and write to it at the same time.
	rlActiveTextureSlot(SHADOW_SLOT);
	rlDisableTexture();
	rlActiveTextureSlot(0);

	// Bounding sphere of the level (tiles are centered on integer * TILE_SIZE).
	Vector3 center = {
		(state.level.grid_size.x - 1) * TILE_SIZE * 0.5f,
		0.0f,
		(state.level.grid_size.y - 1) * TILE_SIZE * 0.5f
	};
	float w = state.level.grid_size.x * TILE_SIZE;
	float d = state.level.grid_size.y * TILE_SIZE;
	float r = 0.5f * sqrtf(w * w + d * d) + 2.0f;

	// Light sits outside the sphere along light_dir (which points toward the light).
	float dist = r + 5.0f;
	float near_p = dist - r - 3.0f;
	float far_p = dist + r + 3.0f;
	shadow_depth_range = far_p - near_p;

	Vector3 dir = state.level.light_dir;
	Vector3 up = (fabsf(dir.y) > 0.99f) ? (Vector3){ 0, 0, 1 } : (Vector3){ 0, 1, 0 };

	Camera3D light_cam = { 0 };
	light_cam.position = Vector3Add(center, Vector3Scale(dir, dist));
	light_cam.target = center;
	light_cam.up = up;
	light_cam.projection = CAMERA_ORTHOGRAPHIC;
	light_cam.fovy = r * 2.0f;

	Matrix view = MatrixLookAt(light_cam.position, light_cam.target, light_cam.up);
	Matrix proj = MatrixOrtho(-r, r, -r, r, near_p, far_p);   // tight near/far = good depth precision

	BeginTextureMode(state.level.shadow_map);
		ClearBackground(WHITE);
		BeginMode3D(light_cam);
			rlSetMatrixProjection(proj);   // override raylib's default 0.01..1000 ortho
			draw_shadow_casters();
		EndMode3D();
	EndTextureMode();

	return MatrixMultiply(view, proj);
}

int main() {
	init();
	RenderTexture2D shadow_map = create_shadow_map();
	state.level.shadow_map = shadow_map;

	// Shadow uniforms.
	int vp_loc    = GetShaderLocation(state.shader, "lightVP");
	int map_loc   = GetShaderLocation(state.shader, "shadowMap");
	int texel_loc = GetShaderLocation(state.shader, "shadowTexel");
	int bias_loc  = GetShaderLocation(state.shader, "shadowBias");

	int slot = SHADOW_SLOT;
	SetShaderValue(state.shader, map_loc, &slot, SHADER_UNIFORM_INT);
	float texel = 1.0f / (float)SHADOWMAP_RES;
	SetShaderValue(state.shader, texel_loc, &texel, SHADER_UNIFORM_FLOAT);

	while (state.is_running) {
		update();

		Matrix light_vp = shadow_pass();
		SetShaderValueMatrix(state.shader, vp_loc, light_vp);
		float bias = 0.04f / shadow_depth_range;   // 0.04 world units, in depth space
		SetShaderValue(state.shader, bias_loc, &bias, SHADER_UNIFORM_FLOAT);

		BeginDrawing();
			ClearBackground(BLACK);

			rlActiveTextureSlot(SHADOW_SLOT);
			rlEnableTexture(shadow_map.depth.id);
			rlActiveTextureSlot(0);

			BeginMode3D(state.camera);
				draw();
			EndMode3D();
		EndDrawing();
	}

	rlUnloadTexture(shadow_map.depth.id);
	rlUnloadFramebuffer(shadow_map.id);
	CloseWindow();
	return 0;
}
