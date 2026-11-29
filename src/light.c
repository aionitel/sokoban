#include "pch.h"
#include "light.h"
#include "state.h"

static int shadow_depth_range = 1.0f;

static Matrix shadow_pass(Level *level) {
	// The depth texture is bound for sampling during the main pass. Unbind it
	// so we never read from and write to it at the same time.
	rlActiveTextureSlot(SHADOW_SLOT);
	rlDisableTexture();
	rlActiveTextureSlot(0);

	// Bounding sphere of the level (tiles are centered on integer * TILE_SIZE).
	Vector3 center = {
		(level->grid_size.x - 1) * TILE_SIZE * 0.5f,
		0.0f,
		(level->grid_size.y - 1) * TILE_SIZE * 0.5f
	};
	float w = level->grid_size.x * TILE_SIZE;
	float d = level->grid_size.y * TILE_SIZE;
	float r = 0.5f * sqrtf(w * w + d * d) + 2.0f;

	// Light sits outside the sphere along light_dir (which points toward the light).
	float dist = r + 5.0f;
	float near_p = dist - r - 3.0f;
	float far_p = dist + r + 3.0f;
	shadow_depth_range = far_p - near_p;

	Vector3 dir = level->light_dir;
	Vector3 up = (fabsf(dir.y) > 0.99f) ? (Vector3){ 0, 0, 1 } : (Vector3){ 0, 1, 0 };

	Camera3D light_cam = { 0 };
	light_cam.position = Vector3Add(center, Vector3Scale(dir, dist));
	light_cam.target = center;
	light_cam.up = up;
	light_cam.projection = CAMERA_ORTHOGRAPHIC;
	light_cam.fovy = r * 2.0f;

	Matrix view = MatrixLookAt(light_cam.position, light_cam.target, light_cam.up);
	Matrix proj = MatrixOrtho(-r, r, -r, r, near_p, far_p);   // tight near/far = good depth precision

	BeginTextureMode(level->light.shadow_map);
		ClearBackground(WHITE);
		BeginMode3D(light_cam);
			rlSetMatrixProjection(proj);   // override raylib's default 0.01..1000 ortho
				draw(*level);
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

void init_light(Light *light) {
	RenderTexture2D shadow_map = create_shadow_map();
	light->shadow_map = shadow_map;
	light->shadow_map = shadow_map;

	// Shadow uniforms.
	int vp_loc    = GetShaderLocation(light->shader, "lightVP");
	int map_loc   = GetShaderLocation(light->shader, "shadowMap");
	int texel_loc = GetShaderLocation(light->shader, "shadowTexel");
	int bias_loc  = GetShaderLocation(light->shader, "shadowBias");

	int slot = SHADOW_SLOT;
	SetShaderValue(light->shader, map_loc, &slot, SHADER_UNIFORM_INT);
	float texel = 1.0f / (float)SHADOWMAP_RES;
	SetShaderValue(light->shader, texel_loc, &texel, SHADER_UNIFORM_FLOAT);

	SetShaderValue(light->grass_shader, GetShaderLocation(light->grass_shader, "shadowMap"), &slot, SHADER_UNIFORM_INT);
	SetShaderValue(light->grass_shader, GetShaderLocation(light->grass_shader, "shadowTexel"), &texel, SHADER_UNIFORM_FLOAT);
	int g_vp_loc   = GetShaderLocation(light->grass_shader, "lightVP");
	int g_bias_loc = GetShaderLocation(light->grass_shader, "shadowBias");

	light->vp_loc = vp_loc;
	light->bias_loc = bias_loc;
	light->g_vp_loc = g_vp_loc;
	light->g_bias_loc = g_bias_loc;
}

void update_light(Light *light, Level *level) {
	Matrix light_vp = shadow_pass(level);
	SetShaderValueMatrix(light->shader, light->vp_loc, light_vp);
	float bias = 0.04f / shadow_depth_range;   // 0.04 world units, in depth space
	SetShaderValue(light->shader, light->bias_loc, &bias, SHADER_UNIFORM_FLOAT);
	SetShaderValueMatrix(light->grass_shader, light->g_vp_loc, light_vp);
	SetShaderValue(light->grass_shader, light->g_bias_loc, &bias, SHADER_UNIFORM_FLOAT);
}
