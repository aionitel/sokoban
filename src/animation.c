#include "pch.h"
#include "settings.h"
#include "state.h"

void player_animation(Entity *e) {
	/*
	int id = get_player_id(*level);
	Model *model = &level->entities[id].model;
	ModelAnimation *animations = level->entities[id].animations;
	int index = level->entities[id].current_index;
	*/

	Model *model = &e->model;
	ModelAnimation *animations = e->animations;
	int index = e->current_index;

    float dt = GetFrameTime();

    static bool anim_transition = false;
    static int current_index = 0;
    static int prev_index = 0;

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

