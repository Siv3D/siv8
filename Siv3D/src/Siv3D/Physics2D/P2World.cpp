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

# include "P2PreparedData.hpp"
# include <Siv3D/ScopeExit.hpp>
# include <mutex>

namespace s3d
{
	namespace
	{
		// Box2D uses a process-wide table for world slots. Independent worlds step without this lock.
		std::mutex& WorldMutex()
		{
			static std::mutex mutex;
			return mutex;
		}

		b2WorldDef MakeWorldDef(const P2WorldSettings& settings)
		{
			if ((settings.frequency < 1) || (1'000'000'000 < settings.frequency) || (settings.subSteps < 1)
				|| (settings.workerCount < 1) || (B2_MAX_WORKERS < settings.workerCount))
			{
				throw Error{ "P2World: invalid frequency, subSteps or workerCount." };
			}

			auto def = b2DefaultWorldDef();
			def.gravity = detail::P2Vector(settings.gravity);
			def.restitutionThreshold = static_cast<float>(settings.restitutionThreshold);
			def.hitEventThreshold = static_cast<float>(settings.hitEventThreshold);
			def.frictionCallback = settings.mixFriction;
			def.restitutionCallback = settings.mixRestitution;
			def.enableSleep = settings.enableSleep;
			def.enableContinuous = settings.enableContinuous;
			def.workerCount = settings.workerCount;
			if ((def.restitutionThreshold < 0) || (def.hitEventThreshold < 0))
			{
				throw Error{ "P2World: speed thresholds must be non-negative." };
			}
			return def;
		}

		b2BodyDef MakeBodyDef(const P2BodyDef& body)
		{
			auto def = b2DefaultBodyDef();
			switch (body.type)
			{
			case P2Static:
				def.type = b2_staticBody;
				break;
			case P2Kinematic:
				def.type = b2_kinematicBody;
				break;
			case P2Dynamic:
				def.type = b2_dynamicBody;
				break;
			default:
				throw Error{ "P2World: invalid body type." };
			}

			if (body.useContactRule && (body.type != P2Dynamic))
			{
				throw Error{ "P2World: useContactRule requires a dynamic body." };
			}

			if (((!body.isEnabled || !body.isAwake || (body.type == P2Static))
					&& (!body.velocity.isZero() || (body.angularVelocity != 0)))
				|| (body.lockX && (body.velocity.x != 0)) || (body.lockY && (body.velocity.y != 0))
				|| (body.lockRotation && (body.angularVelocity != 0)))
			{
				throw Error{ "P2World: initial velocity conflicts with the body type, state or motion locks." };
			}

			if ((body.linearDamping < 0) || (body.angularDamping < 0) || (body.sleepThreshold < 0) || (body.safetyFactor < 0))
			{
				throw Error{ "P2World: damping, sleepThreshold and safetyFactor must be non-negative." };
			}

			def.position = detail::P2Vector(body.pos);
			if (body.angle != 0)
			{
				def.rotation = detail::P2Rotation(body.angle);
			}
			def.linearDamping = static_cast<float>(body.linearDamping);
			def.angularDamping = static_cast<float>(body.angularDamping);
			def.gravityScale = static_cast<float>(body.gravityScale);
			def.sleepThreshold = static_cast<float>(body.sleepThreshold);
			def.safetyFactor = static_cast<float>(body.safetyFactor);
			def.motionLocks = { body.lockX, body.lockY, body.lockRotation };
			def.enableSleep = body.enableSleep;
			def.isAwake = body.isAwake;
			def.isEnabled = body.isEnabled;
			def.isBullet = body.isBullet;
			def.enableContactRecycling = (body.enableContactRecycling && !body.useContactRule);
			return def;
		}

		b2ShapeDef MakeShapeDef(const P2ShapeDef& shape, const bool useContactRule)
		{
			auto def = b2DefaultShapeDef();
			def.density = static_cast<float>(shape.density.value_or(shape.isSensor ? 0.0 : 1.0));
			def.material = detail::P2MakeSurface(shape.surface);
			if (def.density < 0)
			{
				throw Error{ "P2World: density must be non-negative." };
			}

			def.filter = { shape.filter.category, shape.filter.mask, shape.filter.group };
			def.isSensor = shape.isSensor;
			def.enableSensorEvents = shape.enableSensorEvents;
			def.enableCustomFiltering = shape.enableCustomFiltering;
			def.enablePreSolveEvents = (useContactRule && !shape.isSensor);
			def.enableContactEvents = ((static_cast<uint8>(shape.events) & static_cast<uint8>(P2Event::Contact)) != 0);
			def.enableHitEvents = ((static_cast<uint8>(shape.events) & static_cast<uint8>(P2Event::Hit)) != 0);
			return def;
		}

		b2ShapeId CreateShape(const b2BodyId body, const detail::P2Geometry& geometry, const b2ShapeDef& def)
		{
			if (geometry.circle)
			{
				const b2Circle circle{ geometry.center, geometry.halfSize.x };
				return b2CreateCircleShape(body, &def, &circle);
			}

			const b2Polygon box = b2MakeOffsetBox(geometry.halfSize.x, geometry.halfSize.y, geometry.center, b2Rot_identity);
			return b2CreatePolygonShape(body, &def, &box);
		}
	}

	namespace detail
	{
		P2Geometry::P2Geometry(const Circle& c)
			: center{ P2Vector(c.center) }
			, halfSize{ static_cast<float>(c.r), 0 }
			, circle{ true }
		{
			if (!(0 < halfSize.x))
			{
				throw Error{ "P2World: a circle must have a positive radius." };
			}
		}

		P2Geometry::P2Geometry(const RectF& r)
			: center{ P2Vector(r.center()) }
			, halfSize{ static_cast<float>(r.w * 0.5), static_cast<float>(r.h * 0.5) }
			, circle{ false }
		{
			if (!((0 < halfSize.x) && (0 < halfSize.y))
				|| ((center.x - halfSize.x) == (center.x + halfSize.x))
				|| ((center.y - halfSize.y) == (center.y + halfSize.y)))
			{
				throw Error{ "P2World: a box must have positive width and height in local coordinates." };
			}
		}

		P2WorldDetail::P2WorldDetail(const P2WorldSettings& config, P2WorldDetail* const replacing)
			: settings{ config }
		{
			const auto def = MakeWorldDef(settings);
			const std::lock_guard lock{ WorldMutex() };
			static uint64 nextEpoch = 1;
			// Initialize Box2D's shared timer scale before any worker can read it.
			(void)b2GetMilliseconds(b2GetTicks());
			if (replacing)
			{
				// clear() also works when all native world slots are in use.
				replacing->state->world = nullptr;
				b2DestroyWorld(replacing->handle);
				replacing->handle = {};
			}
			handle = b2CreateWorld(&def);
			if (B2_IS_NULL(handle))
			{
				throw Error{ "P2World: could not create a Box2D world." };
			}
			epoch = nextEpoch++;
			state->world = this;
		}

		P2WorldDetail::~P2WorldDetail()
		{
			state->world = nullptr;
			if (B2_IS_NON_NULL(handle))
			{
				const std::lock_guard lock{ WorldMutex() };
				b2DestroyWorld(handle);
			}
		}

		P2BodyID P2WorldDetail::bodyID(const b2BodyId id) const noexcept
		{
			const auto it = bodyIndices.find(b2StoreBodyId(id));
			if (it == bodyIndices.end())
			{
				return{};
			}
			const uint32 index = it->second;
			return{ epoch, index, bodies.data[index].generation };
		}

		P2ShapeInfo P2WorldDetail::info(const b2ShapeId id) const noexcept
		{
			const auto it = shapeIndices.find(b2StoreShapeId(id));
			if (it == shapeIndices.end())
			{
				return{};
			}
			const auto [index, child] = it->second;
			const auto& slot = shapes.data[index];
			return{ slot.owner, { epoch, index, slot.generation }, child, slot.tag };
		}

		P2BodyID P2WorldDetail::create(const P2BodyDef& body, const P2Geometry& geometry, const P2ShapeDef& shape)
		{
			ensureEditable();
			const auto def = MakeBodyDef(body);
			const uint32 index = bodies.acquire();
			auto& slot = bodies.data[index];
			slot.handle = b2CreateBody(handle, &def);
			if (B2_IS_NULL(slot.handle))
			{
				bodies.release(index);
				throw Error{ "P2World: could not create a body." };
			}

			const P2BodyID id{ epoch, index, slot.generation };
			try
			{
				bodyIndices.emplace(b2StoreBodyId(slot.handle), index);
				slot.useContactRule = body.useContactRule;
				addShape(id, geometry, shape);
				if ((body.type == P2Dynamic) && !(0 < b2Body_GetMass(slot.handle)))
				{
					throw Error{ "P2World: a dynamic body requires positive mass." };
				}
			}
			catch (...)
			{
				destroy(id);
				throw;
			}

			// b2BodyDef velocities refer to the origin. Public velocities refer to the final center of mass.
			if (!body.velocity.isZero())
			{
				b2Body_SetLinearVelocity(slot.handle, P2Vector(body.velocity));
			}
			if (body.angularVelocity != 0)
			{
				b2Body_SetAngularVelocity(slot.handle, static_cast<float>(body.angularVelocity));
			}
			return id;
		}

		uint32 P2WorldDetail::acquirePolygon(const std::shared_ptr<const P2PreparedData>& data)
		{
			if (freePolygon == P2End)
			{
				polygons.emplace_back();
				freePolygon = static_cast<uint32>(polygons.size() - 1);
			}

			const uint32 index = freePolygon;
			auto& instance = polygons[index];
			if (1 < data->pieces.size())
			{
				instance.children.reserve(data->pieces.size());
			}
			instance.data = data;
			freePolygon = instance.nextFree;
			return index;
		}

		void P2WorldDetail::releaseShape(const uint32 index) noexcept
		{
			const auto& slot = shapes.data[index];
			if (B2_IS_NON_NULL(slot.handle))
			{
				for (const auto child : children(slot))
				{
					shapeIndices.erase(b2StoreShapeId(child));
				}
			}
			if (slot.polygon != P2End)
			{
				auto& instance = polygons[slot.polygon];
				instance.data.reset();
				instance.children.clear();
				instance.nextFree = freePolygon;
				freePolygon = slot.polygon;
			}
			shapes.release(index);
		}

		P2ShapeID P2WorldDetail::addShape(const P2BodyID body, const P2Geometry& geometry, const P2ShapeDef& shape)
		{
			const auto bodyHandle = editable(body);
			auto& parent = bodies.data[body.index];
			auto def = MakeShapeDef(shape, parent.useContactRule);
			const auto* data = (geometry.prepared ? geometry.prepared->get() : nullptr);
			const size_t count = (data ? data->pieces.size() : 1);
			def.updateBodyMass = (count == 1);

			const uint32 index = shapes.acquire();
			auto& slot = shapes.data[index];
			b2ShapeId pending{};
			try
			{
				if (data)
				{
					slot.polygon = acquirePolygon(*geometry.prepared);
				}

				for (uint32 child = 0; child < count; ++child)
				{
					// A 16-bit native generation can wrap while an old End event is still pending.
					for (int32 attempt = 0; ; ++attempt)
					{
						pending = (data ? b2CreatePolygonShape(bodyHandle, &def, &data->pieces[child])
							: CreateShape(bodyHandle, geometry, def));
						if (B2_IS_NULL(pending))
						{
							throw Error{ "P2World: could not create a shape." };
						}
						if (shapeIndices.emplace(b2StoreShapeId(pending), P2Child{ index, child }).second)
						{
							break;
						}
						if (attempt != 0)
						{
							throw Error{ "P2World: could not allocate a distinct shape ID." };
						}
						b2DestroyShape(pending, def.updateBodyMass);
					}

					if (child == 0)
					{
						slot.handle = pending;
					}
					if (1 < count)
					{
						polygons[slot.polygon].children.push_back(pending);
					}
					pending = {};
				}
			}
			catch (...)
			{
				if (B2_IS_NON_NULL(pending))
				{
					b2DestroyShape(pending, def.updateBodyMass);
				}
				if (B2_IS_NON_NULL(slot.handle))
				{
					for (const auto child : children(slot))
					{
						b2DestroyShape(child, false);
					}
				}
				if (1 < count)
				{
					// Clear Box2D's dirty mass flag after rolling back a batch.
					b2Body_UpdateMassFromShapes(bodyHandle);
				}
				releaseShape(index);
				throw;
			}

			if (1 < count)
			{
				b2Body_UpdateMassFromShapes(bodyHandle);
			}
			slot.owner = body;
			slot.tag = shape.tag;
			slot.createdAt = updates;
			if (parent.last == P2End)
			{
				parent.first = index;
			}
			else
			{
				shapes.data[parent.last].next = index;
			}
			parent.last = index;
			return{ epoch, index, slot.generation };
		}

		void P2WorldDetail::destroy(const P2BodyID id) noexcept
		{
			auto& slot = bodies.data[id.index];
			if (queryDepth)
			{
				// A destructor cannot throw or mutate the tree being traversed.
				slot.nextFree = pendingDestroy;
				pendingDestroy = id.index;
				return;
			}
			if (slot.targetIndex != P2End)
			{
				removeTarget(slot);
			}
			b2DestroyBody(slot.handle);
			bodyIndices.erase(b2StoreBodyId(slot.handle));

			for (uint32 index = slot.first; index != P2End;)
			{
				auto& part = shapes.data[index];
				const uint32 next = part.next;
				if (part.createdAt == updates)
				{
					releaseShape(index);
				}
				else
				{
					part.retired = true;
					part.next = retiredHead;
					retiredHead = index;
				}
				index = next;
			}
			bodies.release(id.index);
		}

		void P2WorldDetail::releaseRetired() noexcept
		{
			while (retiredHead != P2End)
			{
				const uint32 index = retiredHead;
				const auto& part = shapes.data[index];
				retiredHead = part.next;
				releaseShape(index);
			}
		}

		P2StepEvents P2WorldDetail::step(Array<P2MoveEvent>* const moves)
		{
			ensureEditable();
			if (dispatchDepth)
			{
				throw Error{ "P2World::step() cannot run during event dispatch." };
			}

			if (updates == 0)
			{
				installCallbacks();
			}
			const float timeStep = (1.0f / settings.frequency);
			if (not targets.isEmpty())
			{
				prepareTargets(timeStep);
			}
			b2World_Step(handle, timeStep, settings.subSteps);
			++updates;

			const ScopeExit release{ [this] { releaseRetired(); } };
			collectEvents(moves);
			return P2StepEvents{ *this };
		}
	}

	P2World::P2World(const P2WorldSettings& settings)
		: m_detail{ std::make_shared<detail::P2WorldDetail>(settings) } {}

	P2World::P2World(P2World&&) noexcept = default;

	P2World& P2World::operator =(P2World&&) noexcept = default;

	P2World::~P2World() = default;

	detail::P2WorldDetail& P2World::world() const
	{
		if (not m_detail)
		{
			throw Error{ "P2World: this world has been moved." };
		}
		return *m_detail;
	}

	void P2World::clear()
	{
		auto& current = world();
		current.ensureEditable();
		if (current.dispatchDepth)
		{
			throw Error{ "P2World::clear() cannot run during event dispatch." };
		}
		auto fresh = std::make_shared<detail::P2WorldDetail>(current.settings, &current);
		fresh->contactRule = std::move(current.contactRule);
		fresh->customFilter = std::move(current.customFilter);
		m_detail = std::move(fresh);
	}

	size_t P2World::numBodies() const
	{
		return world().bodyIndices.size();
	}

	Optional<P2BodyRef> P2World::findBody(const P2BodyID id) const
	{
		if (m_detail && m_detail->valid(id))
		{
			return P2BodyRef{ m_detail->state, id };
		}
		return none;
	}

	Vec2 P2World::getGravity() const
	{
		return world().settings.gravity;
	}

	void P2World::setGravity(const Vec2 gravity)
	{
		auto& w = world();
		w.ensureEditable();
		b2World_SetGravity(w.handle, detail::P2Vector(gravity));
		w.settings.gravity = gravity;
	}

	P2StepClock P2World::makeClock(const int32 maxSteps) const
	{
		return P2StepClock{ world().settings.frequency, maxSteps };
	}

	P2StepEvents P2World::step()
	{
		return world().step(nullptr);
	}

	P2StepEvents P2World::step(Array<P2MoveEvent>& moves)
	{
		return world().step(&moves);
	}

	Optional<P2Contact> P2World::getContact(const P2ContactID id) const
	{
		return world().getContact(id);
	}

	void P2World::registerContactRule(std::function<bool(const P2ContactContext&)> rule)
	{
		auto& w = world();
		w.ensureEditable();
		if (w.updates || !rule)
		{
			throw Error{ "P2World: register a valid contact rule before the first step." };
		}
		w.contactRule = std::move(rule);
	}

	void P2World::registerCustomFilter(std::function<bool(const P2FilterContext&)> filter)
	{
		auto& w = world();
		w.ensureEditable();
		if (w.updates || !filter)
		{
			throw Error{ "P2World: register a valid custom filter before the first step." };
		}
		w.customFilter = std::move(filter);
	}

	P2Body P2World::createStatic(const Circle& circle, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Static, .pos = circle.center }, Circle{ 0, 0, circle.r }, def);
	}

	P2Body P2World::createStatic(const RectF& rect, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Static, .pos = rect.center() }, RectF{ (-rect.w * 0.5), (-rect.h * 0.5), rect.w, rect.h }, def);
	}

	P2Body P2World::createKinematic(const Circle& circle, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Kinematic, .pos = circle.center }, Circle{ 0, 0, circle.r }, def);
	}

	P2Body P2World::createKinematic(const RectF& rect, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Kinematic, .pos = rect.center() }, RectF{ (-rect.w * 0.5), (-rect.h * 0.5), rect.w, rect.h }, def);
	}

	P2Body P2World::createDynamic(const Circle& circle, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Dynamic, .pos = circle.center }, Circle{ 0, 0, circle.r }, def);
	}

	P2Body P2World::createDynamic(const RectF& rect, const P2ShapeDef& def)
	{
		return createBody({ .type = P2Dynamic, .pos = rect.center() }, RectF{ (-rect.w * 0.5), (-rect.h * 0.5), rect.w, rect.h }, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body, const Circle& circle, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ circle }, shape) };
	}

	P2Body P2World::createBody(const P2BodyDef& body, const RectF& rect, const P2ShapeDef& shape)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, detail::P2Geometry{ rect }, shape) };
	}
}
