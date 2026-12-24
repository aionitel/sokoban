#include "pch.h"
#include "settings.h"
#include "state.h"

void draw_capsule(dGeomID geom, Vector3 position) {
	dBodyID body = dGeomGetBody(geom);
	const dReal *dpos = dBodyGetPosition(body);
	const dReal *rot = dBodyGetRotation(body);

	float pos[3] = { position.x, dpos[1], position.z };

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

	DrawCapsuleWires(startPos, endPos, (float)radius, 16, 16, GREEN);
}

void collision_callback(void *data, dGeomID o1, dGeomID o2){
	Physics *physics = (Physics *)data;

    dContact contacts[MAX_CONTACTS];

    int n = dCollide(o1, o2, MAX_CONTACTS, &contacts[0].geom, sizeof(dContact));
    if (n <= 0) return;

    for (int i = 0; i < n; i++){
        int g1 = dGeomGetClass(o1);
        int g2 = dGeomGetClass(o2);
        dBodyID b1 = dGeomGetBody(o1);
        dBodyID b2 = dGeomGetBody(o2);

        contacts[i].surface.mode = dContactApprox1 | dContactBounce;
        contacts[i].surface.mu = 0.0;
        contacts[i].surface.bounce = 1;
        contacts[i].surface.bounce_vel = 0;
        contacts[i].surface.soft_erp = 0.2;
        contacts[i].surface.soft_cfm = 1e-4;

        dJointID c = dJointCreateContact(physics->world, physics->contact_group, &contacts[i]);

        dJointAttach(c, b1, b2);
    }
}

void init_physics(Level *level) {
	dInitODE();
	dWorldID world = dWorldCreate();
	assert(world);
	dWorldSetGravity(world, 0, GRAVITY, 0);
	dWorldSetQuickStepNumIterations(world, 20);
	dSpaceID space = dHashSpaceCreate(0);
	assert(space);
	dJointGroupID contact_group = dJointGroupCreate(0);
	assert(contact_group);
	dGeomID ground = dCreatePlane(space, 0, 1, 0, 0);
	assert(ground);

	dBodyID body = dBodyCreate(world);
	assert(body);

	const float radius = 0.2;
	const float length = 0.3;
	const float mass_offset = 0.1;
	dMass mass;
	dMassSetCapsule(&mass, 1, 3, 0.5, 0.5); // 3 specifies Z-axis alignment for mass
	dBodySetMass(body, &mass);
	dGeomID geom = dCreateCapsule(space, radius, length);
	dGeomSetBody(geom, body);
	dBodySetPosition(body, 0, 0.5, 0);
	dBodySetAngularDamping(body, 0.1);

	dQuaternion q;
	dMatrix3 r;
	dRFromEulerAngles(&r, -90.0 * DEG2RAD, 0.0, 0.0);
	dRtoQ(r, q);
	dBodySetQuaternion(body, q);

	Physics *physics = &level->physics;
	physics->world = world;
	physics->space = space;
	physics->contact_group = contact_group;
	physics->body = body;
	physics->geom = geom;
	physics->test = 5;
}

#define PUSH_SPEED   8.0f   // lower = slower, heavier egg
#define SETTLE       0.4f  // lower = more rocking at the end (try 0.4 to 1.0)
#define ROLL_RADIUS  0.4f   // raise if it spins too much for the distance
#define REST_Y       0.2f   // height of the egg's centre when lying down
#define HALF_LENGTH  0.2f  // lifts the egg so a tipped end doesn't sink
#define TILT_MAX     0.25f  // end-to-end wobble, radians
#define CURVE_MAX    0.08f  // sideways drift mid-roll

static float rand_signed(void) {
	return (float)rand() / RAND_MAX * 2.0f - 1.0f; // -1 to 1
}

static void egg_movement(Matrix *transform, Vector3 *egg_pos, Vector3 player_pos, Entity *egg) {
	// ---- match these two to your egg mesh ----
	// model_fix must lay the egg along Z with the POINTY end toward +Z. Use exactly one line.
	const Quaternion model_fix = QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, PI/2);    // mesh stands upright (long axis Y)
	//const Quaternion model_fix = QuaternionIdentity();                                 // long axis is already Z
	//const Quaternion model_fix = QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, -PI/2); // long axis is X
	const Vector3 mesh_centre = { 0.0f, 0.0f, 0.0f }; // only change if the mesh origin isn't the egg's middle

	// false: the egg never turns to face a push. It rolls sideways and tumbles lengthways.
	// true: it gradually swivels side-on to the push (the previous behaviour).
	const bool  swivel    = false;

	const float rest_dip  = 0.09f; // pointy end rests slightly low (radians)
	const float turn_dist = 0.40f; // swivel distance (only used if swivel is true)
	const float tip_freq  = 11.0f; // end-to-end wobble speed
	const float tip_damp  = 0.18f; // end-to-end wobble fade

/*
	static bool started, moving, arrived;
	static Vector3 last_player, start, target, pos, drawn, vel, side;
	static float yaw, roll, flip, tip, tip_vel; // orientation is never reset, only added to
	*/

	if (!egg->started) { egg->last_player = player_pos; egg->started = true; } // no fake push on frame 1

	float dt = fminf(GetFrameTime(), 0.05f);

	bool touching = fabsf(player_pos.x - egg_pos->x) < 0.4f &&
	                fabsf(player_pos.z - egg_pos->z) < 0.4f;

	Vector3 move = Vector3Subtract(player_pos, egg->last_player);
	Vector3 push = {
		(float)((move.x > 1e-5f) - (move.x < -1e-5f)),
		0.0f,
		(float)((move.z > 1e-5f) - (move.z < -1e-5f))
	};
	egg->last_player = player_pos;

	// at rest, follow egg_pos in case other code moved the egg (level reset etc.)
	if (!egg->moving) egg->pos = egg->drawn = (Vector3){ egg_pos->x, 0.0f, egg_pos->z };

	if (touching && (push.x != 0.0f || push.z != 0.0f) && (!egg->moving || egg->arrived)) {
		egg->target = Vector3Add(egg->moving ? egg->target : egg->pos, push);
		egg->start = egg->pos;
		egg->moving = true;
		egg->arrived = false;

		// "side" is where the pointy end sits, sideways to this push: the path curves away from it
		Vector3 d = Vector3Normalize(Vector3Subtract(egg->target, egg->start));
		if (swivel) {
			float turn = remainderf(atan2f(d.z, -d.x) - egg->yaw, PI);
			egg->side = (Vector3){ sinf(egg->yaw + turn), 0.0f, cosf(egg->yaw + turn) };
			egg->yaw += Clamp(turn, -0.01f, 0.01f); // tiny nudge: an end-on push swivels that same way
		} else {
			Vector3 nose = Vector3Scale((Vector3){ sinf(egg->yaw), 0.0f, cosf(egg->yaw) }, cosf(egg->flip));
			egg->side = Vector3Subtract(nose, Vector3Scale(d, Vector3DotProduct(nose, d)));
		}
	}

	// small fixed-size steps, so it behaves the same at any frame rate
	int steps = 1 + (int)(dt * 240.0f);
	float h = dt / steps;

	for (int i = 0; i < steps; i++) {
		// end-to-end wobble
		egg->tip_vel -= (tip_freq * tip_freq * egg->tip + 2.0f * tip_damp * tip_freq * egg->tip_vel) * h;
		egg->tip += egg->tip_vel * h;

		if (!egg->moving) continue;

		// roll to the target, then rock back and forth over it
		float freq = egg->arrived ? PUSH_SPEED * 1.7f : PUSH_SPEED;
		float damp = egg->arrived ? SETTLE * 0.4f : 0.6f;
		egg->vel.x += (freq * freq * (egg->target.x - egg->pos.x) - 2.0f * damp * freq * egg->vel.x) * h;
		egg->vel.z += (freq * freq * (egg->target.z - egg->pos.z) - 2.0f * damp * freq * egg->vel.z) * h;
		egg->pos.x += egg->vel.x * h;
		egg->pos.z += egg->vel.z * h;

		Vector3 seg = Vector3Subtract(egg->target, egg->start);
		float progress = Vector3DotProduct(Vector3Subtract(egg->pos, egg->start), seg) / Vector3DotProduct(seg, seg);
		if (!egg->arrived && progress >= 1.0f) { // got there: start settling
			egg->arrived = true;
			egg->tip_vel = -TILT_MAX * tip_freq * (0.7f + 0.1f * rand_signed()); // pointy end bobs
		}

		// an egg rolls in a curve around its pointy end
		float arc = egg->arrived ? 0.0f : sinf(PI * Clamp(progress, 0.0f, 1.0f));
		float bend = CURVE_MAX * arc * arc;
		Vector3 next = { egg->pos.x - egg->side.x * bend, 0.0f, egg->pos.z - egg->side.z * bend };

		// rotate only as far as the egg really travelled
		if (swivel) {
			float dx = next.x - egg->drawn.x, dz = next.z - egg->drawn.z;
			float dist = sqrtf(dx * dx + dz * dz);
			if (dist > 1e-7f) {
				egg->yaw += remainderf(atan2f(dz, -dx) - egg->yaw, PI) * (1.0f - expf(-dist / turn_dist));
				egg->roll += (dz * sinf(egg->yaw) - dx * cosf(egg->yaw)) / ROLL_RADIUS;
			}
		} else {
			// travel along the egg tumbles it (half a turn per square), travel across it rolls it
			float dx = egg->vel.x * h, dz = egg->vel.z * h;
			egg->flip += (dx * sinf(egg->yaw) + dz * cosf(egg->yaw)) * PI;
			egg->roll += (dz * sinf(egg->yaw) - dx * cosf(egg->yaw)) * cosf(egg->flip) / ROLL_RADIUS;
		}
		egg->drawn = next;

		if (egg->arrived && Vector3Distance(egg->pos, egg->target) < 0.001f && Vector3Length(egg->vel) < 0.01f) {
			egg->moving = false;
			egg->vel = (Vector3){ 0 };
			egg->pos = egg->drawn = egg->target;
			egg->flip = roundf(egg->flip / PI) * PI; // lie exactly flat
		}
	}

	egg->yaw = remainderf(egg->yaw, 2.0f * PI);
	egg->roll = remainderf(egg->roll, 2.0f * PI);
	egg->flip = remainderf(egg->flip, 2.0f * PI);

	egg_pos->x = egg->drawn.x;
	egg_pos->z = egg->drawn.z;
	egg_pos->y = REST_Y + HALF_LENGTH * sinf(egg->tip) * sinf(egg->tip)
	           + 0.3f * REST_Y * sinf(egg->flip) * sinf(egg->flip); // rise while standing on end mid-tumble

	Quaternion pose = QuaternionMultiply(
		QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, egg->yaw),
		QuaternionMultiply(
			QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, egg->flip + cosf(egg->flip) * (rest_dip + egg->tip)),
			QuaternionFromAxisAngle((Vector3){ 0, 0, 1 }, egg->roll)));

	Matrix m = MatrixMultiply(MatrixTranslate(-mesh_centre.x, -mesh_centre.y, -mesh_centre.z),
	                          MatrixScale(0.3f, 0.3f, 0.3f));
	m = MatrixMultiply(m, QuaternionToMatrix(QuaternionMultiply(pose, model_fix)));
	m = MatrixMultiply(m, MatrixTranslate(egg_pos->x, egg_pos->y, egg_pos->z));
	*transform = m;
}

void update_physics(Level *level) {
	for (int i = 0; i < level->entity_count; i++) {
		int player_id = get_player_id(*level);

		if (level->entities[i].type == EGG) {
			egg_movement(
				&level->entities[i].model.transform,
				&level->entities[i].world_pos,
				level->entities[player_id].world_pos,
				&level->entities[i]
			);
		}
	}
}
