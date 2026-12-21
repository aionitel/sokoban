#include "pch.h"
#include "settings.h"
#include "state.h"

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
        contacts[i].surface.mu = 0.3;
        contacts[i].surface.bounce = BOUNCE;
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

#define PHYSICS_HZ       60
#define PHYSICS_DT       (1.0 / PHYSICS_HZ)
#define MAX_FRAME_TIME   0.05
#define TIME_SCALE       1.0

void update_physics(Level *level) {
	Physics *physics = &level->physics;
	assert(physics->world);
	assert(physics->space);
	assert(physics->contact_group);

	const dReal *pos = dBodyGetPosition(physics->body);
	const dReal *quat = dBodyGetQuaternion(physics->body);
	assert(quat);

	Quaternion q = { 0 };

	level->entities[1].world_pos.y = pos[1];

    static double accumulator = 0.0;

    // Frame time, scaled and clamped
    double frame = GetFrameTime() * TIME_SCALE;
    if (frame > MAX_FRAME_TIME) frame = MAX_FRAME_TIME;
    accumulator += frame;

    // Run as many fixed steps as the elapsed time allows
    //while (accumulator >= PHYSICS_DT) {
		egg_movement(
			&level->entities[1].model.transform,
			&level->entities[1].world_pos,
			&q,
			level->entities[0].world_pos,
			q,
			physics->body
		);

		// PHYSICS UPDATE!
		dSpaceCollide(physics->space, physics, &collision_callback);
		dWorldQuickStep(physics->world, (dReal)1.0f / (dReal)FPS);
		//dWorldQuickStep(physics->world, PHYSICS_DT);
		dJointGroupEmpty(physics->contact_group);

        accumulator -= PHYSICS_DT;
	//}
}
