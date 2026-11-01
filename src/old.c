#include "pch.h"
#include "settings.h"

dWorldID world;
dJointGroupID contact_group;

void collision_callback(void *data, dGeomID o1, dGeomID o2){
    dContact contacts[MAX_CONTACTS];

    int n = dCollide(o1, o2, MAX_CONTACTS, &contacts[0].geom, sizeof(dContact));
    if (n <= 0) return;

    for (int i = 0; i < n; i++){
        int g1 = dGeomGetClass(o1);
        int g2 = dGeomGetClass(o2);
        dBodyID b1 = dGeomGetBody(o1);
        dBodyID b2 = dGeomGetBody(o2);

        contacts[i].surface.mode = dContactApprox1 | dContactBounce;
        contacts[i].surface.mu = 0.3;
        contacts[i].surface.bounce = 0;
        contacts[i].surface.bounce_vel = 0;
        contacts[i].surface.soft_erp = 0.2;
        contacts[i].surface.soft_cfm = 1e-4;

        dJointID c = dJointCreateContact(world, contact_group, &contacts[i]);

        dJointAttach(c, b1, b2);
    }
}

void draw_capsule(dGeomID geom) {
	dBodyID body = dGeomGetBody(geom);
	//const dReal *pos = dBodyGetPosition(body);
	const dReal *rot = dBodyGetRotation(body);

	const float pos[3] = {0, 0, 0};

	// 1. Get dimensions from ODE geom
	dReal radius, length;
	dGeomCapsuleGetParams(geom, &radius, &length);

	// 2. ODE capsules are aligned to the local Z-axis by default.
	// The half-length of the cylinder portion:
	dReal halfCylinder = length * 0.5f;

	// 3. Define local start and end cap centers relative to body origin (0,0,0)
	// Local Z goes from - (half + radius) to + (half + radius), 
	// but Raylib's startPos/endPos represent the *sphere cap centers*, 
	// which are at local (0, 0, -halfCylinder) and (0, 0, +halfCylinder).
	Vector3 localStart = { 0.0f, 0.0f, -halfCylinder };
	Vector3 localEnd   = { 0.0f, 0.0f,  halfCylinder };

	// 4. Transform local coordinates to world space using ODE's 3x4 rotation/position matrix (rot)
	// ODE matrices are row-major 3x4: [ R0 R1 R2 P0 | R4 R5 R6 P1 | R8 R9 R10 P2 ]
	Vector3 startPos = {
		(float)(rot[0] * localStart.x + rot[1] * localStart.y + rot[2] * localStart.z + pos[0]),
		(float)(rot[4] * localStart.x + rot[5] * localStart.y + rot[6] * localStart.z + pos[1]),
		(float)(rot[8] * localStart.x + rot[9] * localStart.y + rot[10]* localStart.z + pos[2])
	};

	Vector3 endPos = {
		(float)(rot[0] * localEnd.x + rot[1] * localEnd.y + rot[2] * localEnd.z + pos[0]),
		(float)(rot[4] * localEnd.x + rot[5] * localEnd.y + rot[6] * localEnd.z + pos[1]),
		(float)(rot[8] * localEnd.x + rot[9] * localEnd.y + rot[10]* localEnd.z + pos[2])
	};

	DrawCapsuleWires(startPos, endPos, 0.5, 16, 16, GREEN);
}

void print_counter() {
    static int counter = 0;
    counter++;
    printf("COUNT %i\n", counter);
}

void print_vector3(Vector3 v) {
    printf("Vector3: { x: %.3f, y: %.3f, z: %.3f }\n", v.x, v.y, v.z);
}

static Camera3D create_camera() {
	const float camera_distance = 5.0f;
	const float camera_height = 7.0f;

 	Camera3D camera = { 0 };
    camera.target = (Vector3){NUM_TILES_X / 2 - 0.5, 0.5f, NUM_TILES_Z / 2};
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

// Helper to interpolate angles smoothly via the shortest path
static float lerp_angle(float start, float target, float progress) {
    float diff = target - start;
    // Normalize difference to [-180, 180] to prevent spinning the wrong way
    while (diff < -180.0f) diff += 360.0f;
    while (diff > 180.0f) diff -= 360.0f;
    return start + diff * progress;
}

static void egg_movement(Vector3 *egg_pos, Quaternion *egg_rot, Vector3 player_pos, Quaternion start_egg_rot, dBodyID *body, Vector3 world_tip) {
	float dt = GetFrameTime();

	const float spacing = 0.4f;
	const float radius = 0.2f;

	static float travel_distance = 0.0f;
	static bool is_rolling = false;
	static Vector3 last_pos = { 0 };
	static Vector3 roll_dir = { 0 };
	static Vector3 target = { 0 };
	static Vector3 axis = { 0 };

	bool collision = false;
	if (player_pos.x - spacing < egg_pos->x &&
		player_pos.x + spacing > egg_pos->x &&
		player_pos.z - spacing < egg_pos->z &&
		player_pos.z + spacing > egg_pos->z
	) {
		collision = true;
	}

	if (collision && !is_rolling) {
		is_rolling = true;

		if (last_pos.x < player_pos.x) roll_dir.x = 1;
		if (last_pos.x > player_pos.x) roll_dir.x = -1;
		if (last_pos.z < player_pos.z) roll_dir.z = 1;
		if (last_pos.z > player_pos.z) roll_dir.z = -1;

		target.x = egg_pos->x + roll_dir.x;
		target.y = egg_pos->y;
		target.z = egg_pos->z + roll_dir.z;

		const dReal *vel = dBodyGetAngularVel(*body);
		float vel_x = vel[0];
		float vel_y = vel[1];
		float vel_z = vel[2];

		float kick = 99;

		vel_x += roll_dir.z * kick;
		vel_y += roll_dir.y * kick;
		vel_z += -roll_dir.x * kick;

		float torque = 7 / dt;
		//if (roundf(world_tip.x) == roll_dir.x || roundf(world_tip.z) == roll_dir.z) torque = 6 / dt;
		printf("APPLY TORQUE %f\n", torque);
		dBodyAddTorque(*body, roll_dir.z * torque, 0.0f, -roll_dir.x * torque);

		float sideways_variance = ((float)rand() / RAND_MAX - 0.5f) * 500;
		float final_torque_x = (roll_dir.z * torque) + (-roll_dir.x * sideways_variance);
		float final_torque_z = (-roll_dir.x * torque) + (roll_dir.z * sideways_variance);

		//dBodyAddTorque(*body, final_torque_x, 0, final_torque_z);
	}

	if (is_rolling) {
		const float roll_speed = 4;

		float distance = roll_speed * dt;
		float angle = distance / radius;

		egg_pos->x += roll_dir.x * dt * roll_speed;
		egg_pos->z += roll_dir.z * dt * roll_speed;

		if (Vector3Distance(*egg_pos, target) < dt * roll_speed) {
			printf("FIN\n");
			is_rolling = false;
			*egg_pos = target;
			dBodySetTorque(*body, 0, 0, 0);
			dBodySetAngularVel(*body, 0, 0, 0);
		}
	} else {
		travel_distance = 0.0f;
		roll_dir = (Vector3){ 0 };
	}

	last_pos = player_pos;
}

static void player_movement(Camera3D camera, Vector3 *pos, float *rot, int *index, bool camera_mode) {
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
			if (target_pos.x > NUM_TILES_X - 1) return;
			if (target_pos.z > NUM_TILES_Z - 1) return;

            start_rot_y = *rot;
            target_rot_y = target_rots[pressed_index];
            
            is_moving = true;
            move_progress = 0.0f;
        }
    }
}

static void player_animation(Model *model, ModelAnimation *animations, int index) {
    float dt = GetFrameTime();

    static bool anim_transition = false;
    static int current_index = 6;
    static int prev_index = 6;

    static float current_animation_time = 0.0f;
    static float prev_animation_time = 0.0f;

    static float blend_factor = 1.0f; // Start fully on current
    static float blend_time = 0.2f;

    // Temporary storage to hold the exact interpolated pose if interrupted mid-transition
    static Transform *mid_transition_pose = NULL;

    float animation_speed = (current_index == 6) ? IDLE_SPEED : WALK_SPEED;

    // 1. Trigger transition on new index input (allow interruption)
    if (index != current_index) {
        // If we interrupt an ongoing transition, bake the current blend state 
        // into a pseudo-previous state so it doesn't pop.
        if (anim_transition && mid_transition_pose != NULL) {
            // We treat the current target as the new source, and reset our blend clock
            prev_index = current_index;
            prev_animation_time = current_animation_time;
        } else if (!anim_transition) {
            prev_index = current_index;
            prev_animation_time = current_animation_time;
        }

        current_index = (index == 6) ? 6 : index; // Set new target index
        current_animation_time = 0.0f;           // Reset new anim timeline

        blend_factor = 0.0f;
        anim_transition = true;
    }

    ModelAnimation curr_anim = animations[current_index];
    ModelAnimation prev_anim = animations[prev_index];

    // Compute timings for current animation
    float curr_len = (float)curr_anim.frameCount / animation_speed;
    float curr_dur = curr_len / (float)curr_anim.frameCount;
    current_animation_time += dt;
    if (current_animation_time > curr_len) current_animation_time = 0.0f;
    int curr_frame = (int)(current_animation_time / curr_dur) % curr_anim.frameCount;

    if (anim_transition) {
        blend_factor += dt / blend_time;
        if (blend_factor >= 1.0f) {
            blend_factor = 1.0f;
            anim_transition = false; // Transition complete
            if (mid_transition_pose) {
                MemFree(mid_transition_pose);
                mid_transition_pose = NULL;
            }
        }

        // Compute timing for previous animation so it keeps moving during cross-fade
        float prev_speed = (prev_index == 6) ? IDLE_SPEED : WALK_SPEED;
        float prev_len = (float)prev_anim.frameCount / prev_speed;
        float prev_dur = prev_len / (float)prev_anim.frameCount;
        prev_animation_time += dt;
        int prev_frame = (int)(prev_animation_time / prev_dur) % prev_anim.frameCount;

        // Allocate temporary blended pose array
        Transform *active_pose = (Transform *)MemAlloc(model->boneCount * sizeof(Transform));

        for (int i = 0; i < model->boneCount; i++) {
            Transform poseA = prev_anim.framePoses[prev_frame][i];
            Transform poseB = curr_anim.framePoses[curr_frame][i];

            active_pose[i].translation.x = poseA.translation.x * (1.0f - blend_factor) + poseB.translation.x * blend_factor;
            active_pose[i].translation.y = poseA.translation.y * (1.0f - blend_factor) + poseB.translation.y * blend_factor;
            active_pose[i].translation.z = poseA.translation.z * (1.0f - blend_factor) + poseB.translation.z * blend_factor;

            active_pose[i].rotation = QuaternionSlerp(poseA.rotation, poseB.rotation, blend_factor);

            active_pose[i].scale.x = poseA.scale.x * (1.0f - blend_factor) + poseB.scale.x * blend_factor;
            active_pose[i].scale.y = poseA.scale.y * (1.0f - blend_factor) + poseB.scale.y * blend_factor;
            active_pose[i].scale.z = poseA.scale.z * (1.0f - blend_factor) + poseB.scale.z * blend_factor;
        }

        // Cache current mid-transition frame for safety if interrupted again
        if (mid_transition_pose) MemFree(mid_transition_pose);
        mid_transition_pose = active_pose;

        ModelAnimation blended_animation = curr_anim;
        blended_animation.frameCount = 1;
        Transform *single_pose_array = active_pose;
        blended_animation.framePoses = &single_pose_array;

        UpdateModelAnimation(*model, blended_animation, 0);
    } else {
        // Normal playback when not transitioning
        UpdateModelAnimation(*model, curr_anim, curr_frame);
    }
}

static void old_player_animation(Model *model, ModelAnimation *animations, int index) {
    float dt = GetFrameTime();

    static bool anim_transition = false;
    static int current_index = 6;
    static int prev_index = 6;
    
    static float current_animation_time = 0.0f;
    static float prev_animation_time = 0.0f;
    
    static float blend_factor = 0.0f;
    static float blend_time = 0.2f;

    float animation_speed = (current_index == 6) ? IDLE_SPEED : WALK_SPEED;

    // 1. Trigger transition on Space press
    if (index != current_index && !anim_transition) {
        prev_index = current_index;
        current_index = (current_index == 6) ? 11 : 6; // Switch to new target index ONCE
        
        prev_animation_time = current_animation_time; // Capture where old anim was
        current_animation_time = 0.0f;                // Reset new anim timeline
        
        blend_factor = 0.0f;
        anim_transition = true;
    }

    ModelAnimation curr_anim = animations[current_index];
    ModelAnimation prev_anim = animations[prev_index];

    // Compute timings for current animation
    float curr_len = (float)curr_anim.frameCount / animation_speed;
    float curr_dur = curr_len / (float)curr_anim.frameCount;
    current_animation_time += dt;
    if (current_animation_time > curr_len) current_animation_time = 0.0f;
    int curr_frame = (int)(current_animation_time / curr_dur) % curr_anim.frameCount;

    if (anim_transition) {
        blend_factor += dt / blend_time;
        if (blend_factor >= 1.0f) {
            blend_factor = 1.0f;
            anim_transition = false; // Transition complete
        }

        // Compute timing for previous animation so it keeps moving during cross-fade
        float prev_speed = (prev_index == 6) ? IDLE_SPEED : WALK_SPEED;
        float prev_len = (float)prev_anim.frameCount / prev_speed;
        float prev_dur = prev_len / (float)prev_anim.frameCount;
        prev_animation_time += dt;
        int prev_frame = (int)(prev_animation_time / prev_dur) % prev_anim.frameCount;

        // Allocate temporary blended pose array
        Transform *active_pose = (Transform *)MemAlloc(model->boneCount * sizeof(Transform));

        for (int i = 0; i < model->boneCount; i++) {
            // Use the actual dynamic frame indices, not hardcoded [0]!
            Transform poseA = prev_anim.framePoses[prev_frame][i];
            Transform poseB = curr_anim.framePoses[curr_frame][i];

            active_pose[i].translation.x = poseA.translation.x * (1.0f - blend_factor) + poseB.translation.x * blend_factor;
            active_pose[i].translation.y = poseA.translation.y * (1.0f - blend_factor) + poseB.translation.y * blend_factor;
            active_pose[i].translation.z = poseA.translation.z * (1.0f - blend_factor) + poseB.translation.z * blend_factor;

            active_pose[i].rotation = QuaternionSlerp(poseA.rotation, poseB.rotation, blend_factor);

            active_pose[i].scale.x = poseA.scale.x * (1.0f - blend_factor) + poseB.scale.x * blend_factor;
            active_pose[i].scale.y = poseA.scale.y * (1.0f - blend_factor) + poseB.scale.y * blend_factor;
            active_pose[i].scale.z = poseA.scale.z * (1.0f - blend_factor) + poseB.scale.z * blend_factor;
        }

        ModelAnimation blended_animation = curr_anim;
        blended_animation.frameCount = 1;
        Transform *single_pose_array = active_pose;
        blended_animation.framePoses = &single_pose_array;

        UpdateModelAnimation(*model, blended_animation, 0);
        MemFree(active_pose);
    } else {
        // Normal playback when not transitioning
        UpdateModelAnimation(*model, curr_anim, curr_frame);
    }
}

int main() {
	const Vector3 start_player_pos = {3, -0.05, 2};
	const Vector3 start_egg_pos = { 3, 0.1, 3 };
	const float player_scale = 0.55;
	const Quaternion start_egg_rot = QuaternionFromEuler(0, 0, DEG2RAD * 90);
	//const Quaternion start_egg_rot = QuaternionFromEuler(0, 0, 0);
	const float egg_scale = 0.3f;
	static bool camera_mode = false;
	static bool show_grid = false;

	SetConfigFlags(0);
	SetTraceLogLevel(LOG_NONE); 
	//SetConfigFlags(FLAG_MSAA_4X_HINT);
	InitWindow(WIDTH, HEIGHT, "");
	SetTargetFPS(FPS);
	DisableCursor();

    dInitODE();
    world = dWorldCreate();
    assert(world);
	dWorldSetGravity(world, 0, GRAVITY, 0);
	dWorldSetQuickStepNumIterations(world, 100);
	dSpaceID space = dHashSpaceCreate(0);
	assert(space);
	contact_group = dJointGroupCreate(0);
	assert(contact_group);
	dGeomID ground = dCreatePlane(space, 0, 1, 0, 0);
	assert(ground);

	dBodyID body = dBodyCreate(world);
	assert(body);

	const float mass_offset = 0.1;
	dMass mass;
	dMassSetCapsule(&mass, 1, 3, 0.5, 0.5); // 3 specifies Z-axis alignment for mass
	//dMassTranslate(&mass, 0, 0, mass_offset);
	dBodySetMass(body, &mass);
	dGeomID geom = dCreateCapsule(space, 0.5, 0.5);
	dGeomSetBody(geom, body);
	//dGeomSetOffsetPosition(geom, 0.0f, mass_offset, 0.0f);
	dBodySetPosition(body, 0, 1.0, 0);
	dBodySetAngularDamping(body, 0.1);
	//dBodySetMaxAngularSpeed(body, 5);

	Camera3D camera = create_camera();

   	const char *model_path = "res/chicken/chicken_mat.glb";
	Model model = LoadModel(model_path);
	//assert(IsModelReady(model));

	const Color orange = (Color){255, 130, 0, 255};
	model.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = GOLD;
	model.materials[1].maps[MATERIAL_MAP_DIFFUSE].color = orange;
	model.materials[2].maps[MATERIAL_MAP_DIFFUSE].color = orange;
	model.materials[3].maps[MATERIAL_MAP_DIFFUSE].color = BLACK;
	model.materials[4].maps[MATERIAL_MAP_DIFFUSE].color = RED;

	Shader shader = LoadShader("res/shaders/light.vs", "res/shaders/soft_light.fs");
	//assert(IsShaderReady(shader));

	for (int i = 0; i < model.materialCount; i++) {
		model.materials[i].shader = shader;
	}

	int anim_index = 6;
	int anim_count = 0;
	ModelAnimation *animations = LoadModelAnimations(model_path, &anim_count);
	//assert(IsModelAnimationValid(model, *animations));
	for (int i = 0; i < anim_count; i++) {
		printf("ANIM %s\n", animations[i].name);
	}

	Vector3 player_pos = start_player_pos;
	float player_rot = 0;

	Vector3 egg_pos = start_egg_pos;
	Quaternion egg_rot = start_egg_rot;

	Model egg = LoadModel("res/egg/egg.obj");
	//assert(IsModelReady(egg));
	Texture2D egg_texture = LoadTexture("res/egg/egg.png");
	//assert(IsTextureReady(egg_texture));
	for (int i = 0; i < egg.materialCount; i++) {
		egg.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture = egg_texture;
		egg.materials[i].shader = shader;
	}

	Model cube_model = LoadModelFromMesh(GenMeshCube(TILE_SIZE - 0.05, 0.1f, TILE_SIZE - 0.05));
	for (int i = 0; i < cube_model.materialCount; i++) {
		cube_model.materials[i].shader = shader;
	}

	bool is_fullscreen = false;
	int monitor = GetCurrentMonitor();
	int monitorWidth = GetMonitorWidth(monitor);
	int monitorHeight = GetMonitorHeight(monitor);
	Vector3 tip = {0, 1, 0};

	while (!WindowShouldClose()) {
		SetWindowTitle(TextFormat("Sokoban | %d FPS", GetFPS()));

		if (IsKeyPressed(KEY_F)) is_fullscreen = !is_fullscreen;
		if (is_fullscreen) {
			SetWindowSize(monitorWidth, monitorHeight);
            SetWindowPosition(0, 0);
		} else {
			SetWindowSize(WIDTH, HEIGHT);
            SetWindowPosition((monitorWidth - WIDTH) / 2, (monitorHeight - HEIGHT) / 2);
		}
		if (IsKeyPressed(KEY_C)) {
			Camera3D new_cam = create_camera();
			camera = new_cam;
		}
		if (IsKeyPressed(KEY_R)) {
			player_pos = start_player_pos;
			player_rot = 0.0f;
			egg_pos = start_egg_pos;
			egg_rot = start_egg_rot;
		}
		if (IsKeyPressed(KEY_C)) camera_mode = !camera_mode;
		if (camera_mode) UpdateCamera(&camera, CAMERA_FREE);

		player_movement(camera, &player_pos, &player_rot, &anim_index, camera_mode);
		player_animation(&model, animations, anim_index);

		const dReal *pos = dBodyGetPosition(body);
		const dReal *rot = dBodyGetRotation(body);
		const dReal *quat = dBodyGetQuaternion(body);
		const dReal *ang_vel = dBodyGetAngularVel(body);
		Vector3 vel = (Vector3){ang_vel[0], ang_vel[1], ang_vel[2]};

		// Map ODE's [w, x, y, z] layout to Raylib's [x, y, z, w]
		Quaternion ray_quat = {
			(float)quat[1],
			(float)quat[2],
			(float)quat[3],
			(float)quat[0]
		};

		// FIX: If your egg model's local height axis is Y (like standard models) 
		// and ODE's capsule is Z, rotate it locally by applying a fixed offset quaternion.
		// (Adjust the axis {1,0,0} and angle if your model needs a different correction)
		Quaternion local_correction = QuaternionFromAxisAngle((Vector3){1.0f, 0.0f, 0.0f}, DEG2RAD * -90.0f);
		Quaternion quat_final = QuaternionMultiply(ray_quat, local_correction);
		Vector3 world_tip = Vector3RotateByQuaternion(tip, quat_final);
		//printf("WORLD TIP\n");
		//print_vector3(world_tip);
		//printf("\n");

		Matrix matScale = MatrixScale(egg_scale, egg_scale, egg_scale);
		Matrix matRot = QuaternionToMatrix(quat_final);
		Matrix matTrans = MatrixTranslate(egg_pos.x, pos[1] - 0.4, egg_pos.z);

		Matrix transform = MatrixIdentity();
		transform = MatrixMultiply(transform, matScale);
		transform = MatrixMultiply(transform, matRot);
		transform = MatrixMultiply(transform, matTrans);

		egg.transform = transform;

		egg_movement(&egg_pos, &egg_rot, player_pos, start_egg_rot, &body, world_tip);

		float dt = GetFrameTime();

		// PHYSICS.
		dSpaceCollide(space, NULL, &collision_callback);
		dWorldQuickStep(world, (dReal)1.0f / (dReal)FPS);
		dJointGroupEmpty(contact_group);

		BeginDrawing();
			ClearBackground(BLACK);

			BeginMode3D(camera);
				if (IsKeyPressed(KEY_G)) show_grid = !show_grid;
				if (show_grid) {
					DrawGrid(NUM_TILES_X * NUM_TILES_Z, TILE_SIZE);TILE_SIZE,
					draw_capsule(geom);
				}
				DrawModelEx(model, player_pos, (Vector3){0.0f, 1.0f, 0.0f}, player_rot, (Vector3){player_scale, player_scale, player_scale}, WHITE);
				DrawModel(egg, Vector3Zero(), 1.0f, WHITE);

				for (int x = 0; x < NUM_TILES_X; x++) {
					for (int z = 0; z < NUM_TILES_Z; z++) {
						DrawModel(
							cube_model,
							(Vector3){ 
								x * TILE_SIZE,
								-0.1f, 
								z * TILE_SIZE
							},
							1.0f, LIME);

						DrawCubeWires(
							(Vector3){ 
								//(x * TILE_SIZE) + (TILE_SIZE / 2.0f), 
								x * TILE_SIZE,
								-0.1f, 
								z * TILE_SIZE
								//(z * TILE_SIZE) + (TILE_SIZE / 2.0f) 
							},
							TILE_SIZE, 0.1f, TILE_SIZE, DARKGREEN
						);
					}
				}
			EndMode3D();
		EndDrawing();
	}

	CloseWindow();
	return 0;
}

