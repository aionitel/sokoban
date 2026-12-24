#include "pch.h"
#include "settings.h"
#include "state.h"

/*
static void egg_movement(Matrix *transform, Vector3 *egg_pos, Quaternion *egg_rot, Vector3 player_pos, Quaternion start_egg_rot, dBodyID body) {
	float dt = GetFrameTime();

	const float spacing = 0.4f;
	const float radius = 0.2f;

	static float travel_distance = 0.0f;
	static bool is_rolling = false;
	static Vector3 last_pos = { 0 };
	static Vector3 roll_dir = { 0 };
	static Vector3 target = { 0 };
	static Vector3 axis = { 0 };
	static float scale = 0.3f;
	Matrix scale_m = MatrixScale(scale, scale, scale);
	Matrix trans_m = MatrixTranslate(egg_pos->x, egg_pos->y, egg_pos->z);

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
		target.y = 0.15f;
		target.z = egg_pos->z + roll_dir.z;

		float torque = 5 / dt;
		//if (roundf(world_tip.x) == roll_dir.x || roundf(world_tip.z) == roll_dir.z) torque = 6 / dt;
		//printf("APPLY TORQUE %f\n", torque);
		dBodyAddTorque(body, roll_dir.z * torque, 0.0f, -roll_dir.x * torque);
	}

	if (is_rolling) {
		const float roll_speed = 4;

		float distance = roll_speed * dt;
		float angle = distance / radius;

		egg_pos->x += roll_dir.x * dt * roll_speed;
		egg_pos->z += roll_dir.z * dt * roll_speed;

		Vector3 new_pos = { egg_pos->x, 0.15f, egg_pos->z };

		if (Vector3Distance(new_pos, target) < dt * roll_speed) {
			//printf("FIN\n");
			is_rolling = false;
			*egg_pos = target;
			dBodySetTorque(body, 0, 0, 0);
			dBodySetAngularVel(body, 0, 0, 0);
		}
	} else {
		travel_distance = 0.0f;
		roll_dir = (Vector3){ 0 };
	}

	const dReal *quat = dBodyGetQuaternion(body);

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

	Matrix rot_m = QuaternionToMatrix(quat_final);
	
	Matrix new_transform = MatrixIdentity();
	new_transform = MatrixMultiply(new_transform, scale_m);
	new_transform = MatrixMultiply(new_transform, rot_m);
	new_transform = MatrixMultiply(new_transform, trans_m);

	*transform = new_transform;

	last_pos = player_pos;
}
*/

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

/*
static void egg_movement(Matrix *transform, Vector3 *egg_pos, Vector3 player_pos) {
	static bool moving = false;
	static Vector3 last_player, start, target, base, dir;
	static float s, v, age;                      // progress 0..1, its speed, seconds since push
	static float yaw, yaw_goal, spin, spin_sign; // heading and roll angle
	static float tilt_amp, curve;

	float dt = fminf(GetFrameTime(), 0.05f);

	bool touching = fabsf(player_pos.x - egg_pos->x) < 0.4f &&
	                fabsf(player_pos.z - egg_pos->z) < 0.4f;

	Vector3 move = Vector3Subtract(player_pos, last_player);
	Vector3 push = {
		(float)((move.x > 0) - (move.x < 0)),
		0.0f,
		(float)((move.z > 0) - (move.z < 0))
	};
	last_player = player_pos;

	if (touching && (push.x != 0 || push.z != 0) && (!moving || s > 0.98f)) {
		Vector3 here = { egg_pos->x, 0.0f, egg_pos->z };
		start = moving ? base : here;
		target = Vector3Add(moving ? target : here, push);
		dir = Vector3Normalize(Vector3Subtract(target, start));

		// turn the long axis side-on to the push, the shortest way round
		//yaw_goal = yaw + remainderf(atan2f(dir.z, -dir.x) - yaw, PI);
		//spin_sign = (sinf(yaw_goal) * dir.z - cosf(yaw_goal) * dir.x) > 0 ? 1.0f : -1.0f;

		float heading = atan2f(dir.z, -dir.x);
		yaw_goal = yaw + remainderf(heading - yaw, 2.0f * PI);

		// Canonical reference (doesn't flip when remainderf wraps)
		float cross = sinf(heading) * dir.z - cosf(heading) * dir.x;
		//spin_sign = (cross >= 0.0f) ? 1.0f : -1.0f;
		spin_sign = 1.0f;

		tilt_amp = rand_signed() * TILT_MAX;
		curve = rand_signed() * CURVE_MAX;
		s = 0.0f;
		age = 0.0f;
		moving = true;
	}

	float tilt = 0.0f;
	egg_pos->y = REST_Y;

	if (moving) {
		// damped spring toward the target: soft start, long slow-down, small rock back
		float prev = s;
		v += (PUSH_SPEED * PUSH_SPEED * (1.0f - s) - 2.0f * SETTLE * PUSH_SPEED * v) * dt;
		s += v * dt;
		age += dt;

		// roll angle follows distance travelled, so spin always matches movement
		spin += spin_sign * (s - prev) * Vector3Distance(start, target) / ROLL_RADIUS;
		yaw += (yaw_goal - yaw) * (1.0f - expf(-12.0f * dt));
		tilt = tilt_amp * expf(-3.5f * age) * sinf(12.0f * age);

		base = Vector3Lerp(start, target, s);
		float bend = curve * sinf(PI * Clamp(s, 0.0f, 1.0f));
		egg_pos->x = base.x + dir.z * bend;
		egg_pos->z = base.z - dir.x * bend;
		egg_pos->y += fabsf(sinf(tilt)) * HALF_LENGTH;

		if (age > 1.5f && fabsf(1.0f - s) < 0.002f && fabsf(v) < 0.02f) {
			moving = false;
			v = 0.0f;
			egg_pos->x = target.x;
			egg_pos->z = target.z;
		}
	}

	Quaternion pose = QuaternionMultiply(
		QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, yaw),
		QuaternionMultiply(
			QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, tilt),
			QuaternionFromAxisAngle((Vector3){ 0, 0, 1 }, spin)));

	// If your mesh stands upright (long axis = Y), put your -90 degree X correction here.
	Quaternion model_fix = QuaternionIdentity();

	Matrix m = MatrixScale(0.3f, 0.3f, 0.3f);
	m = MatrixMultiply(m, QuaternionToMatrix(QuaternionMultiply(pose, model_fix)));
	m = MatrixMultiply(m, MatrixTranslate(egg_pos->x, egg_pos->y, egg_pos->z));
	*transform = m;
}
*/

/*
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

	static bool started, moving, arrived;
	static Vector3 last_player, start, target, pos, drawn, vel, side;
	static float yaw, roll, flip, tip, tip_vel; // orientation is never reset, only added to

	bool *started = &egg->started;
	bool *moving = &egg->moving;
	bool *arrived = &egg->arrived;
	Vector3 *last_player = &egg->last_player;
	Vector3 *start = &egg->start;
	Vector3 *target = &egg->target;
	Vector3 *pos = &egg->pos;
	Vector3 *drawn = &egg->drawn;
	Vector3 *vel = &egg->vel;
	Vector3 *side = &egg->side;
	float *yaw = &egg->yaw;
	float *roll = &egg->roll;
	float *flip = &egg->flip;
	float *tip = &egg->tip;
	float *tip_vel = &egg->tip_vel;

	if (!started) { last_player = player_pos; started = true; } // no fake push on frame 1

	float dt = fminf(GetFrameTime(), 0.05f);

	bool touching = fabsf(player_pos.x - egg_pos->x) < 0.4f &&
	                fabsf(player_pos.z - egg_pos->z) < 0.4f;

	Vector3 move = Vector3Subtract(player_pos, last_player);
	Vector3 push = {
		(float)((move.x > 1e-5f) - (move.x < -1e-5f)),
		0.0f,
		(float)((move.z > 1e-5f) - (move.z < -1e-5f))
	};
	last_player = player_pos;

	// at rest, follow egg_pos in case other code moved the egg (level reset etc.)
	if (!moving) pos = drawn = (Vector3){ egg_pos->x, 0.0f, egg_pos->z };

	if (touching && (push.x != 0.0f || push.z != 0.0f) && (!moving || arrived)) {
		target = Vector3Add(moving ? target : pos, push);
		start = pos;
		moving = true;
		arrived = false;

		// "side" is where the pointy end sits, sideways to this push: the path curves away from it
		Vector3 d = Vector3Normalize(Vector3Subtract(target, start));
		if (swivel) {
			float turn = remainderf(atan2f(d.z, -d.x) - yaw, PI);
			side = (Vector3){ sinf(yaw + turn), 0.0f, cosf(yaw + turn) };
			yaw += Clamp(turn, -0.01f, 0.01f); // tiny nudge: an end-on push swivels that same way
		} else {
			Vector3 nose = Vector3Scale((Vector3){ sinf(yaw), 0.0f, cosf(yaw) }, cosf(flip));
			side = Vector3Subtract(nose, Vector3Scale(d, Vector3DotProduct(nose, d)));
		}
	}

	// small fixed-size steps, so it behaves the same at any frame rate
	int steps = 1 + (int)(dt * 240.0f);
	float h = dt / steps;

	for (int i = 0; i < steps; i++) {
		// end-to-end wobble
		tip_vel -= (tip_freq * tip_freq * tip + 2.0f * tip_damp * tip_freq * tip_vel) * h;
		tip += tip_vel * h;

		if (!moving) continue;

		// roll to the target, then rock back and forth over it
		float freq = arrived ? PUSH_SPEED * 1.7f : PUSH_SPEED;
		float damp = arrived ? SETTLE * 0.4f : 0.6f;
		vel.x += (freq * freq * (target.x - pos.x) - 2.0f * damp * freq * vel.x) * h;
		vel.z += (freq * freq * (target.z - pos.z) - 2.0f * damp * freq * vel.z) * h;
		pos.x += vel.x * h;
		pos.z += vel.z * h;

		Vector3 seg = Vector3Subtract(target, start);
		float progress = Vector3DotProduct(Vector3Subtract(pos, start), seg) / Vector3DotProduct(seg, seg);
		if (!arrived && progress >= 1.0f) { // got there: start settling
			arrived = true;
			tip_vel = -TILT_MAX * tip_freq * (0.7f + 0.1f * rand_signed()); // pointy end bobs
		}

		// an egg rolls in a curve around its pointy end
		float arc = arrived ? 0.0f : sinf(PI * Clamp(progress, 0.0f, 1.0f));
		float bend = CURVE_MAX * arc * arc;
		Vector3 next = { pos.x - side.x * bend, 0.0f, pos.z - side.z * bend };

		// rotate only as far as the egg really travelled
		if (swivel) {
			float dx = next.x - drawn.x, dz = next.z - drawn.z;
			float dist = sqrtf(dx * dx + dz * dz);
			if (dist > 1e-7f) {
				yaw += remainderf(atan2f(dz, -dx) - yaw, PI) * (1.0f - expf(-dist / turn_dist));
				roll += (dz * sinf(yaw) - dx * cosf(yaw)) / ROLL_RADIUS;
			}
		} else {
			// travel along the egg tumbles it (half a turn per square), travel across it rolls it
			float dx = vel.x * h, dz = vel.z * h;
			flip += (dx * sinf(yaw) + dz * cosf(yaw)) * PI;
			roll += (dz * sinf(yaw) - dx * cosf(yaw)) * cosf(flip) / ROLL_RADIUS;
		}
		drawn = next;

		if (arrived && Vector3Distance(pos, target) < 0.001f && Vector3Length(vel) < 0.01f) {
			moving = false;
			vel = (Vector3){ 0 };
			pos = drawn = target;
			flip = roundf(flip / PI) * PI; // lie exactly flat
		}
	}

	yaw = remainderf(yaw, 2.0f * PI);
	roll = remainderf(roll, 2.0f * PI);
	flip = remainderf(flip, 2.0f * PI);

	egg_pos->x = drawn.x;
	egg_pos->z = drawn.z;
	egg_pos->y = REST_Y + HALF_LENGTH * sinf(tip) * sinf(tip)
	           + 0.3f * REST_Y * sinf(flip) * sinf(flip); // rise while standing on end mid-tumble

	Quaternion pose = QuaternionMultiply(
		QuaternionFromAxisAngle((Vector3){ 0, 1, 0 }, yaw),
		QuaternionMultiply(
			QuaternionFromAxisAngle((Vector3){ 1, 0, 0 }, flip + cosf(flip) * (rest_dip + tip)),
			QuaternionFromAxisAngle((Vector3){ 0, 0, 1 }, roll)));

	Matrix m = MatrixMultiply(MatrixTranslate(-mesh_centre.x, -mesh_centre.y, -mesh_centre.z),
	                          MatrixScale(0.3f, 0.3f, 0.3f));
	m = MatrixMultiply(m, QuaternionToMatrix(QuaternionMultiply(pose, model_fix)));
	m = MatrixMultiply(m, MatrixTranslate(egg_pos->x, egg_pos->y, egg_pos->z));
	*transform = m;
}
*/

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
	Physics *physics = &level->physics;
	assert(physics->world);
	assert(physics->space);
	assert(physics->contact_group);

	const dReal *pos = dBodyGetPosition(physics->body);
	const dReal *quat = dBodyGetQuaternion(physics->body);
	assert(quat);

	Quaternion q = { 0 };

	//level->entities[1].world_pos.y = pos[1];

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

	// PHYSICS UPDATE!
	dSpaceCollide(physics->space, physics, &collision_callback);
	dWorldQuickStep(physics->world, (dReal)1.0f / (dReal)FPS);
	dJointGroupEmpty(physics->contact_group);
}
