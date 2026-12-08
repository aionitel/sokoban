#ifndef PHYSICS_H
#define PHYSICS_H

#include "pch.h"
#include "state.h"

typedef struct Physics {
	dWorldID world;
	dSpaceID space;
	dJointGroupID contact_group;
	dBodyID body;
	dGeomID geom;

	int test;
} Physics;

void init_physics(Level *level);
void update_physics(Level *level);
void draw_capsule(dGeomID geom, Vector3 position);

#endif
