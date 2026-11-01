#include "pch.h"
#include "state.h"
#include "light.h"

static shadow_depth_range = 1.0f;

// Shadow casters only (no grass).
static void draw_shadow_casterss() {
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
			/*
			DrawModel(
				state.cube_model,
				(Vector3){ x * TILE_SIZE, -0.05f, z * TILE_SIZE },
				1.0f, DARKGREEN
			);
			*/
		}
	}
}

Matrix shadow_passs() {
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
			draw_shadow_casterss();
		EndMode3D();
	EndTextureMode();

	return MatrixMultiply(view, proj);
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

void init_light() {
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

	SetShaderValue(state.grass_shader, GetShaderLocation(state.grass_shader, "shadowMap"), &slot, SHADER_UNIFORM_INT);
	SetShaderValue(state.grass_shader, GetShaderLocation(state.grass_shader, "shadowTexel"), &texel, SHADER_UNIFORM_FLOAT);
	int g_vp_loc   = GetShaderLocation(state.grass_shader, "lightVP");
	int g_bias_loc = GetShaderLocation(state.grass_shader, "shadowBias");

	state.level.vp_loc = vp_loc;
	state.level.bias_loc = bias_loc;
	state.level.g_vp_loc = g_vp_loc;
	state.level.g_bias_loc = g_bias_loc;
}

void update_light() {
	Matrix light_vp = shadow_passs();
	SetShaderValueMatrix(state.shader, state.level.vp_loc, light_vp);
	float bias = 0.04f / shadow_depth_range;   // 0.04 world units, in depth space
	SetShaderValue(state.shader, state.level.bias_loc, &bias, SHADER_UNIFORM_FLOAT);
	SetShaderValueMatrix(state.grass_shader, state.level.g_vp_loc, light_vp);
	SetShaderValue(state.grass_shader, state.level.g_bias_loc, &bias, SHADER_UNIFORM_FLOAT);
}
