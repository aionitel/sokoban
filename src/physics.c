#include "pch.h"
#include "settings.h"
#include "state.h"

void draw_capsule(dGeomID geom) {
	dBodyID body = dGeomGetBody(geom);
	const dReal *pos = dBodyGetPosition(body);
	const dReal *rot = dBodyGetRotation(body);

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
	dWorldSetQuickStepNumIterations(world, 100);
	dSpaceID space = dHashSpaceCreate(0);
	assert(space);
	dJointGroupID contact_group = dJointGroupCreate(0);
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
	dBodySetPosition(body, 0, 3.0, 0);
	dBodySetAngularDamping(body, 0.1);

	//const Quaternion start_egg_rot = QuaternionFromEuler(0, 0, DEG2RAD * 90);
	dQuaternion q = {0.70710678, 0.70710678, 0, 0}; // w, x, y, z: 90° about X
	dBodySetQuaternion(body, q);

	Physics *physics = &level->physics;
	physics->world = world;
	physics->space = space;
	physics->contact_group = contact_group;
	physics->body = body;
	physics->geom = geom;
	physics->test = 5;
}

void update_physics(Level *level) {
	Physics *physics = &level->physics;
	assert(physics->world);
	assert(physics->space);
	assert(physics->contact_group);

	// PHYSICS UPDATE!
	dSpaceCollide(physics->space, physics, &collision_callback);
	dWorldQuickStep(physics->world, (dReal)1.0f / (dReal)FPS);
	dJointGroupEmpty(physics->contact_group);
}
