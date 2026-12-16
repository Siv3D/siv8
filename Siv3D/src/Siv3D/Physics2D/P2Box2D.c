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

# include "P2Box2D.h"

// Box2D 3.2's public world queries discard shapes with zero category or mask,
// even when a positive collision group overrides both. Keep the private tree
// access here and apply the same pair filters as the solid broad phase.
# include "body.h"
# include "contact.h"
# include "island.h"
# include "joint.h"
# include "sensor.h"

typedef struct
{
	b2World* world;
	b2Body* source;
	b2WorldTransform transform;
	const b2Shape* shape;
	b2DistanceInput distance;
	b2BodyId* targets;
	size_t capacity;
	size_t count;
} WakeQuery;

static bool CollectSleeper(int proxyId, uint64_t shapeIndex, void* context)
{
	(void)proxyId;
	WakeQuery* query = context;
	b2World* world = query->world;
	const b2Shape* other = b2Array_Get(world->shapes, (int)shapeIndex);
	b2Body* body = b2Array_Get(world->bodies, other->bodyId);
	if ((body->setIndex < b2_firstSleepingSet)
		|| (other->sensorIndex != B2_NULL_INDEX)
		|| !b2ShouldShapesCollide(query->shape->filter, other->filter)
		|| !b2CanCollide(query->shape->type, other->type)
		|| !b2ShouldBodiesCollide(world, query->source, body))
	{
		return true;
	}

	// Narrow the fat AABB, especially for rotated or thin floors. Leave custom
	// filters and contact rules to the next step, where they normally run.
	query->distance.proxyB = b2MakeShapeDistanceProxy(other);
	query->distance.transform = b2InvMulWorldTransforms(query->transform, b2GetBodyTransformQuick(world, body));
	b2SimplexCache cache = b2_emptySimplexCache;
	const b2DistanceOutput result = b2ComputeShapeDistance(&query->distance, &cache, NULL, 0);
	if (result.distance <= B2_SPECULATIVE_DISTANCE)
	{
		if (query->count < query->capacity)
		{
			query->targets[query->count] = b2MakeBodyId(world, body->id);
		}

		++query->count;
	}

	return true;
}

size_t s3d_P2CollectWakeTargets(b2WorldId worldId, b2BodyId bodyId, b2BodyId* targets, size_t capacity)
{
	b2World* world = b2GetWorldFromId(worldId);
	if (b2GetIdCount(&world->solverSetIdPool) <= b2_firstSleepingSet)
	{
		return 0;
	}

	// An awake non-static body already wakes new contacts in the next step.
	b2Body* body = b2GetBodyFullId(world, bodyId);
	if (body->setIndex != b2_staticSet)
	{
		return 0;
	}

	WakeQuery query = { 0 };
	query.world = world;
	query.source = body;
	query.transform = b2GetBodyTransformQuick(world, body);
	query.distance.useRadii = true;
	query.targets = targets;
	query.capacity = capacity;

	const b2DynamicTree* tree = &world->broadPhase.trees[b2_dynamicBody];
	for (int i = body->headShapeId; i != B2_NULL_INDEX; i = query.shape->nextShapeId)
	{
		query.shape = b2Array_Get(world->shapes, i);
		if (query.shape->sensorIndex == B2_NULL_INDEX)
		{
			query.distance.proxyA = b2MakeShapeDistanceProxy(query.shape);
			b2DynamicTree_OverlapAABBAll(tree, query.shape->aabb, CollectSleeper, &query);
		}
	}

	return query.count;
}

void s3d_P2ClearFixedJointTorques(b2BodyId bodyId)
{
	b2World* world = b2GetWorldLocked(bodyId.world0);
	if (world == NULL)
	{
		return;
	}

	const b2Body* body = b2GetBodyFullId(world, bodyId);
	if (body->type != b2_dynamicBody)
	{
		return;
	}

	// Box2D can retain angular impulses when neither end has inverse inertia.
	// Read the current mass properties, not the previous step's joint data.
	int key = body->headJointKey;
	while (key != B2_NULL_INDEX)
	{
		b2Joint* joint = b2Array_Get(world->joints, key >> 1);
		const int edge = (key & 1);
		key = joint->edges[edge].nextKey;
		const b2Body* other = b2Array_Get(world->bodies, joint->edges[edge ^ 1].bodyId);
		if (other->inertia != 0.0f)
		{
			continue;
		}

		b2JointSim* sim = b2GetJointSim(world, joint);
		switch (joint->type)
		{
		case b2_revoluteJoint:
			sim->revoluteJoint.motorImpulse = 0.0f;
			sim->revoluteJoint.springImpulse = 0.0f;
			sim->revoluteJoint.lowerImpulse = 0.0f;
			sim->revoluteJoint.upperImpulse = 0.0f;
			break;
		case b2_wheelJoint:
			sim->wheelJoint.motorImpulse = 0.0f;
			break;
		case b2_motorJoint:
			sim->motorJoint.angularVelocityImpulse = 0.0f;
			sim->motorJoint.angularSpringImpulse = 0.0f;
			break;
		case b2_prismaticJoint:
			sim->prismaticJoint.impulse.y = 0.0f;
			break;
		case b2_weldJoint:
			sim->weldJoint.angularImpulse = 0.0f;
			break;
		default:
			break;
		}
	}
}

static bool MatchesPart(b2World* world, const s3d_P2PartFilter* part, const b2Contact* contact, int edge)
{
	const int childIndex = (edge == 0 ? contact->shapeIdA : contact->shapeIdB);
	if (childIndex == part->first.index1 - 1)
	{
		return true;
	}
	if (part->samePart == NULL)
	{
		return false;
	}

	const b2Shape* child = b2Array_Get(world->shapes, childIndex);
	const b2ShapeId childId = { childIndex + 1, part->first.world0, child->generation };
	return part->samePart(childId, part->index, part->world);
}

// Match b2Body_GetContactData without fetching solver sets, manifolds or the other body's shapes.
int s3d_P2GetContactBodies(b2BodyId bodyId, const s3d_P2PartFilter* part, b2BodyId otherId, b2BodyId* dst, int capacity)
{
	b2World* world = b2GetWorldLocked(bodyId.world0);
	if (world == NULL)
	{
		return 0;
	}

	const b2Body* body = b2GetBodyFullId(world, bodyId);
	const b2Body* other = B2_IS_NULL(otherId) ? NULL : b2GetBodyFullId(world, otherId);
	// A floor may have far more contacts than the object being tested against it.
	const bool reverse = (dst == NULL && other != NULL && other->contactCount < body->contactCount);
	const b2Body* source = reverse ? other : body;
	const b2Body* target = reverse ? body : other;
	int count = 0;
	int key = source->headContactKey;
	while (key != B2_NULL_INDEX && count < capacity)
	{
		const b2Contact* contact = b2Array_Get(world->contacts, key >> 1);
		const int edge = (key & 1);
		key = contact->edges[edge].nextKey;
		if ((contact->flags & b2_contactTouchingFlag) == 0)
		{
			continue;
		}

		const int partner = contact->edges[edge ^ 1].bodyId;
		if (target != NULL && partner != target->id)
		{
			continue;
		}
		// Part selection always belongs to the original body, even on a reversed walk.
		if (part != NULL && !MatchesPart(world, part, contact, reverse ? (edge ^ 1) : edge))
		{
			continue;
		}
		if (dst == NULL)
		{
			return 1;
		}

		dst[count++] = b2MakeBodyId(world, partner);
	}
	return count;
}

static b2Vec2 PointVelocity(const b2BodyState* state, b2Vec2 offset)
{
	return state ? b2Add(state->linearVelocity, b2CrossSV(state->angularVelocity, offset)) : b2Vec2_zero;
}

// Only existing, solver-approved contacts reach here, in Box2D's primary A/B order.
// Re-evaluate geometry at the current poses. Rotating the old anchors would make
// a rolling wheel appear to lift off. Do not modify the solver or re-run callbacks.
static b2LocalManifold CurrentManifold(const b2Shape* a, const b2Shape* b, b2Transform xf)
{
	switch (a->type)
	{
	case b2_circleShape:
		return b2CollideCircles(&a->circle, &b->circle, xf);
	case b2_capsuleShape:
		if (b->type == b2_circleShape)
		{
			return b2CollideCapsuleAndCircle(&a->capsule, &b->circle, xf);
		}
		return b2CollideCapsules(&a->capsule, &b->capsule, xf);
	case b2_polygonShape:
		if (b->type == b2_circleShape)
		{
			return b2CollidePolygonAndCircle(&a->polygon, &b->circle, xf);
		}
		if (b->type == b2_capsuleShape)
		{
			return b2CollidePolygonAndCapsule(&a->polygon, &b->capsule, xf);
		}
		return b2CollidePolygons(&a->polygon, &b->polygon, xf);
	case b2_segmentShape:
		if (b->type == b2_circleShape)
		{
			return b2CollideSegmentAndCircle(&a->segment, &b->circle, xf);
		}
		if (b->type == b2_capsuleShape)
		{
			return b2CollideSegmentAndCapsule(&a->segment, &b->capsule, xf);
		}
		return b2CollideSegmentAndPolygon(&a->segment, &b->polygon, xf);
	case b2_chainSegmentShape:
	{
		if (b->type == b2_circleShape)
		{
			return b2CollideChainSegmentAndCircle(&a->chainSegment, &b->circle, xf);
		}
		b2SimplexCache cache = { 0 };
		if (b->type == b2_capsuleShape)
		{
			return b2CollideChainSegmentAndCapsule(&a->chainSegment, &b->capsule, xf, &cache);
		}
		return b2CollideChainSegmentAndPolygon(&a->chainSegment, &b->polygon, xf, &cache);
	}
	default:
		return (b2LocalManifold){ 0 };
	}
}

bool s3d_P2GetGroundContact(b2BodyId bodyId, const s3d_P2PartFilter* part, const s3d_P2GroundFilter* filter, s3d_P2GroundContact* result)
{
	b2World* world = b2GetWorldLocked(bodyId.world0);
	if (world == NULL)
	{
		return false;
	}

	b2Body* body = b2GetBodyFullId(world, bodyId);
	float bestAlignment = 0.0f;
	int bestShape = B2_NULL_INDEX;
	int key = body->headContactKey;
	while (key != B2_NULL_INDEX)
	{
		b2Contact* contact = b2Array_Get(world->contacts, key >> 1);
		const int edge = (key & 1);
		key = contact->edges[edge].nextKey;
		if ((contact->flags & b2_contactTouchingFlag) == 0 || (part && !MatchesPart(world, part, contact, edge)))
		{
			continue;
		}

		b2Body* ground = b2Array_Get(world->bodies, contact->edges[edge ^ 1].bodyId);
		const b2BodySim* selfSim = b2GetBodySim(world, body);
		const b2BodySim* groundSim = b2GetBodySim(world, ground);
		const b2WorldTransform xfA = edge == 0 ? selfSim->transform : groundSim->transform;
		const b2WorldTransform xfB = edge == 0 ? groundSim->transform : selfSim->transform;
		const b2LocalManifold manifold = CurrentManifold(b2Array_Get(world->shapes, contact->shapeIdA),
			b2Array_Get(world->shapes, contact->shapeIdB), b2InvMulWorldTransforms(xfA, xfB));
		if (manifold.pointCount == 0)
		{
			continue;
		}
		const b2Vec2 normal = b2RotateVector(xfA.q, edge == 0 ? b2Neg(manifold.normal) : manifold.normal);
		const float alignment = b2Dot(normal, filter->up);
		// Unlike a cosine threshold, this resolves small slopes even when the
		// dot product of two nearly parallel float vectors rounds to 1.
		if (alignment <= bestAlignment || b2AbsFloat(b2Cross(normal, filter->up)) > filter->maxSlopeTangent * alignment)
		{
			continue;
		}

		for (int i = 0; i < manifold.pointCount; ++i)
		{
			const b2LocalManifoldPoint* mp = manifold.points + i;
			if (mp->separation > filter->maxSeparation)
			{
				continue;
			}

			// Move the contact midpoint onto the ground surface, in frame A.
			const b2Vec2 offset = b2MulAdd(b2RotateVector(xfA.q, mp->point), -0.5f * mp->separation, normal);
			const b2Vec2 groundAnchor = b2Add(b2SubPos(xfA.p, groundSim->center), offset);
			const b2Vec2 selfAnchor = b2Add(b2SubPos(xfA.p, selfSim->center), offset);
			const b2Vec2 velocity = PointVelocity(b2GetBodyState(world, ground), groundAnchor);
			const b2Vec2 selfVelocity = PointVelocity(b2GetBodyState(world, body), selfAnchor);
			const b2Vec2 relative = b2Sub(selfVelocity, velocity);
			if (b2Dot(relative, normal) > filter->maxSeparatingSpeed)
			{
				continue;
			}
			if (result == NULL)
			{
				return true;
			}

			bestShape = edge == 0 ? contact->shapeIdB : contact->shapeIdA;
			bestAlignment = alignment;
			result->point = b2OffsetPos(xfA.p, offset);
			result->normal = normal;
			result->velocity = velocity;
			result->relativeVelocity = relative;
			result->separation = mp->separation;
			if (alignment >= 1.0f)
			{
				key = B2_NULL_INDEX;
			}
			break;
		}
	}

	if (bestShape == B2_NULL_INDEX)
	{
		return false;
	}
	const b2Shape* shape = b2Array_Get(world->shapes, bestShape);
	result->shape = (b2ShapeId){ bestShape + 1, bodyId.world0, shape->generation };
	return true;
}

typedef struct
{
	b2BodyId* dst;
	int front;
	int back;
} ContactPairs;

static void AppendContactPair(b2World* world, ContactPairs* pairs, int a, int b)
{
	const b2Body* bodyA = b2Array_Get(world->bodies, a);
	const b2Body* bodyB = b2Array_Get(world->bodies, b);
	// There is at most one contact per pair of native shapes. All occurrences
	// of a body pair take the same path, even if their shape order differs.
	const bool mayRepeat = (bodyA->shapeCount > 1 || bodyB->shapeCount > 1)
		&& bodyA->contactCount > 1 && bodyB->contactCount > 1;
	B2_ASSERT(pairs->front < pairs->back);
	const int index = mayRepeat ? --pairs->back : pairs->front++;
	b2BodyId* pair = pairs->dst + 2 * (size_t)index;
	pair[0] = (b2BodyId){ a + 1, world->worldId, bodyA->generation };
	pair[1] = (b2BodyId){ b + 1, world->worldId, bodyB->generation };
}

int s3d_P2GetContactBodyPairs(b2WorldId worldId, b2BodyId* dst, size_t capacity, int* uniqueCount)
{
	b2World* world = b2GetWorldLocked(worldId.index1 - 1);
	if (world == NULL)
	{
		return 0;
	}

	// Outside a step, all non-touching contacts live in these two arrays.
	// Touching contacts are in the constraint graph or in sleeping sets.
	const int count = b2GetIdCount(&world->contactIdPool)
		- world->solverSets.data[b2_awakeSet].contactSims.count
		- world->solverSets.data[b2_disabledSet].contactSims.count;
	if (count == 0 || capacity < (size_t)count)
	{
		return count;
	}

	ContactPairs pairs = { dst, 0, count };
	if (world->contacts.count <= b2GetIdCount(&world->islandIdPool))
	{
		// Avoid visiting many isolated bodies for a handful of contacts.
		for (int i = 0; i < world->contacts.count && pairs.front < pairs.back; ++i)
		{
			const b2Contact* contact = world->contacts.data + i;
			if (contact->contactId != B2_NULL_INDEX && (contact->flags & b2_contactTouchingFlag) != 0)
			{
				AppendContactPair(world, &pairs, contact->edges[0].bodyId, contact->edges[1].bodyId);
			}
		}
	}
	else
	{
		// Island links contain both endpoints of each touching contact, including sleepers.
		for (int i = b2_awakeSet; i < world->solverSets.count && pairs.front < pairs.back; ++i)
		{
			const b2SolverSet* set = world->solverSets.data + i;
			for (int j = 0; j < set->islandSims.count && pairs.front < pairs.back; ++j)
			{
				const b2Island* island = b2Array_Get(world->islands, set->islandSims.data[j].islandId);
				for (int k = 0; k < island->contacts.count; ++k)
				{
					const b2ContactLink* link = island->contacts.data + k;
					AppendContactPair(world, &pairs, link->bodyIdA, link->bodyIdB);
				}
			}
		}
	}
	B2_ASSERT(pairs.front == pairs.back);
	*uniqueCount = pairs.front;
	return count;
}

static b2Shape* GetShape(b2World* world, b2ShapeId id)
{
	const int index = (id.index1 - 1);
	b2Shape* shape = b2Array_Get(world->shapes, index);
	B2_ASSERT(shape->id == index && shape->generation == id.generation);
	return shape;
}

bool s3d_P2SensorOverlapsBody(const b2ShapeId* sensors, size_t count, b2BodyId other)
{
	b2World* world = b2GetWorld(other.world0);
	const b2Body* body = b2GetBodyFullId(world, other);
	for (size_t i = 0; i < count; ++i)
	{
		const b2Shape* shape = GetShape(world, sensors[i]);
		const b2Sensor* sensor = b2Array_Get(world->sensors, shape->sensorIndex);
		const b2Visitor* visitors = sensor->overlaps2.data;
		const int n = sensor->overlaps2.count;

		// For short lists or a body with many children, scan visitors instead of walking the body.
		if ((n / 8) < body->shapeCount)
		{
			for (int j = 0; j < n; ++j)
			{
				const b2Visitor ref = visitors[j];
				const b2Shape* candidate = b2Array_Get(world->shapes, ref.shapeId);
				if ((candidate->bodyId == body->id) && (candidate->generation == ref.generation) && (candidate->id == ref.shapeId))
				{
					return true;
				}
			}
			continue;
		}

		// Box2D sorts and deduplicates the latest sensor snapshot by shape index.
		for (int index = body->headShapeId; index != B2_NULL_INDEX;)
		{
			const b2Shape* candidate = b2Array_Get(world->shapes, index);
			int lo = 0, hi = n;
			while (lo < hi)
			{
				const int mid = (lo + (hi - lo) / 2);
				if (visitors[mid].shapeId < index)
				{
					lo = mid + 1;
				}
				else
				{
					hi = mid;
				}
			}
			if ((lo < n) && (visitors[lo].shapeId == index) && (visitors[lo].generation == candidate->generation))
			{
				return true;
			}
			index = candidate->nextShapeId;
		}
	}
	return false;
}

float s3d_P2GetRestitutionThreshold(b2ShapeId id)
{
	return GetShape(b2GetWorld(id.world0), id)->restitutionThreshold;
}

void s3d_P2SetRestitutionThreshold(b2ShapeId id, float threshold)
{
	GetShape(b2GetWorld(id.world0), id)->restitutionThreshold = threshold;
}

// Box2D 3.2 skips material mixing when reusing a contact manifold. Invalidate
// just the edited shape's cached poses, preserving its contacts and event IDs.
void s3d_P2RefreshSurfaceContacts(const s3d_P2PartFilter* part)
{
	const b2ShapeId shapeId = part->first;
	b2World* world = b2GetWorld(shapeId.world0);
	const b2Shape* shape = GetShape(world, shapeId);
	if (shape->sensorIndex != B2_NULL_INDEX)
	{
		return;
	}

	int key = b2Array_Get(world->bodies, shape->bodyId)->headContactKey;
	while (key != B2_NULL_INDEX)
	{
		const int contactId = (key >> 1);
		b2Contact* contact = b2Array_Get(world->contacts, contactId);
		const int edge = (key & 1);
		key = contact->edges[edge].nextKey;
		if ((contact->flags & b2_contactTouchingFlag) == 0)
		{
			continue;
		}

		if (!MatchesPart(world, part, contact, edge))
		{
			continue;
		}

		// Waking moves contact simulations from the sleeping set to the graph.
		if (contact->setIndex >= b2_firstSleepingSet)
		{
			b2WakeSolverSet(world, contact->setIndex);
			contact = b2Array_Get(world->contacts, contactId);
		}
		b2GetContactSim(world, contact)->simFlags &= ~b2_simRelativeTransformValid;
	}
}
