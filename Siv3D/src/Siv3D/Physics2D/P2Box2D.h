//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once
# include <box2d/id.h>
# include <box2d/math_types.h>
# include <stdbool.h>
# include <stddef.h>

# ifdef __cplusplus
extern "C" {
# endif

// Writes up to capacity entries and returns the required count.
size_t s3d_P2CollectWakeTargets(b2WorldId worldId, b2BodyId bodyId, b2BodyId* targets, size_t capacity);

// Called only when the body's rotation becomes fixed. Keep all linear impulses.
void s3d_P2ClearFixedJointTorques(b2BodyId body);

// Match the first child directly. Only multi-child parts need a lookup for other children.
typedef struct
{
	b2ShapeId first;
	uint32_t index;
	const void* world;
	bool (*samePart)(b2ShapeId child, uint32_t index, const void* world);
} s3d_P2PartFilter;

// Negative means unspecified. After editing all children, refresh the part's contacts once.
float s3d_P2GetRestitutionThreshold(b2ShapeId id);
void s3d_P2SetRestitutionThreshold(b2ShapeId id, float threshold);

void s3d_P2RefreshSurfaceContacts(const s3d_P2PartFilter* part);

// Every child must be a sensor. The visitor must still be alive in this world.
bool s3d_P2SensorOverlapsBody(const b2ShapeId* sensors, size_t count, b2BodyId other);

// A null part includes the whole body. A null other ID matches any partner.
// With no output buffer, return 1 at the first match. Otherwise write one ID per touching contact.
int s3d_P2GetContactBodies(b2BodyId body, const s3d_P2PartFilter* part, b2BodyId other, b2BodyId* dst, int capacity);

typedef struct
{
	b2Vec2 up;
	float maxSlopeTangent;
	float maxSeparation;
	float maxSeparatingSpeed;
} s3d_P2GroundFilter;

typedef struct
{
	b2ShapeId shape;
	b2Pos point;
	b2Vec2 normal;
	b2Vec2 velocity;
	b2Vec2 relativeVelocity;
	float separation;
} s3d_P2GroundContact;

// A null result stops at the first qualifying point.
bool s3d_P2GetGroundContact(b2BodyId body, const s3d_P2PartFilter* part, const s3d_P2GroundFilter* filter, s3d_P2GroundContact* result);

// Returns the number of touching shape pairs. If capacity (in pairs) is sufficient,
// write two IDs per pair and set uniqueCount to the length of the duplicate-free prefix.
int s3d_P2GetContactBodyPairs(b2WorldId worldId, b2BodyId* dst, size_t capacity, int* uniqueCount);

# ifdef __cplusplus
}
# endif
