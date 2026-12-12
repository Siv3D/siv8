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

# include "P2Wake.h"

// Box2D 3.2's public world queries discard shapes with zero category or mask,
// even when a positive collision group overrides both. Keep the private tree
// access here and apply the same pair filters as the solid broad phase.
# include "body.h"
# include "contact.h"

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

// Box2D 3.2 skips material mixing when reusing a contact manifold. Invalidate
// just the edited shape's cached poses, preserving its contacts and event IDs.
void s3d_P2RefreshSurfaceContacts(b2ShapeId shapeId, s3d_P2SamePart samePart, const void* context)
{
	b2World* world = b2GetWorld(shapeId.world0);
	const int index = (shapeId.index1 - 1);
	const b2Shape* shape = b2Array_Get(world->shapes, index);
	B2_ASSERT(shape->id == index && shape->generation == shapeId.generation);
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

		const int childIndex = (edge == 0 ? contact->shapeIdA : contact->shapeIdB);
		if (childIndex != index)
		{
			if (samePart == NULL)
			{
				continue;
			}
			const b2Shape* child = b2Array_Get(world->shapes, childIndex);
			const b2ShapeId childId = { childIndex + 1, shapeId.world0, child->generation };
			if (!samePart(childId, context))
			{
				continue;
			}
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
