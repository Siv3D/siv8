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
# include "P2ChainData.hpp"
# include <boost/container/small_vector.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <algorithm>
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
			const double density = shape.density.value_or(shape.isSensor ? 0.0 : 1.0);
			def.density = detail::P2Density(density);
			def.material = detail::P2MakeSurface(shape.surface);
			if (density < 0)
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
	}

	namespace detail
	{
		P2PartPlan::P2PartPlan(P2Geometry&& source, const P2ShapeDef& shape, const bool useContactRule, const bool isStatic)
			: geometry{ std::move(source) }
			, def{ MakeShapeDef(shape, useContactRule) }
			, tag{ shape.tag }
			, restitutionThreshold{ P2RestitutionThreshold(shape.surface) }
		{
			if (geometry.isLine())
			{
				if (shape.density.value_or(0) != 0)
				{
					throw Error{ "P2World: segments and chains cannot have mass." };
				}
				def.density = 0;
				const auto* chain = std::get_if<P2Geometry::ChainData>(&geometry.value);
				if (chain && (*chain)->oneSided && (!isStatic || shape.isSensor))
				{
					throw Error{ "P2World: a one-sided chain requires a non-sensor shape on a static body." };
				}
			}
		}

		P2WorldDetail::P2WorldDetail(const P2WorldSettings& config, P2WorldDetail* const replacing)
			: settings{ config }
		{
			auto def = MakeWorldDef(settings);
			const auto& hint = settings.capacity;
			def.capacity = {
				.staticShapeCount = hint.m_staticShapes,
				.dynamicShapeCount = hint.m_dynamicShapes,
				.staticBodyCount = hint.m_staticBodies,
				.dynamicBodyCount = hint.m_dynamicBodies,
				.contactCount = hint.m_contacts,
				.arenaByteCount = hint.m_arenaBytes,
			};

			// Finish potentially throwing reservations before acquiring or replacing a native world.
			bodies.data.reserve(hint.m_bodies);
			bodyKeys.reserve(hint.m_bodies);
			shapes.data.reserve(hint.m_parts);
			shapeIndices.reserve(hint.m_children);
			composites.reserve(hint.m_composites);
			joints.data.reserve(hint.m_joints);
			targets.reserve(hint.m_targets);
			contactBegins.reserve(hint.m_contactBegins);
			contactEnds.reserve(hint.m_contactEnds);
			sensorBegins.reserve(hint.m_sensorBegins);
			sensorEnds.reserve(hint.m_sensorEnds);
			hits.reserve(hint.m_hits);

			const std::lock_guard lock{ WorldMutex() };
			static uint64 nextEpoch = 1;
			if (UINT32_MAX < nextEpoch)
			{
				throw Error{ "P2World: no more world IDs available." };
			}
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
			epoch = static_cast<uint32>(nextEpoch++);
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
			const auto it = bodyKeys.find(b2StoreBodyId(id));
			if (it == bodyKeys.end())
			{
				return{};
			}
			return P2IDAccess::Make<P2BodyID>(epoch, it->second);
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
			return{ P2IDAccess::Make<P2BodyID>(epoch, slot.ownerKey), shapes.id(epoch, index), child, slot.tag };
		}

		P2BodyID P2WorldDetail::create(const P2BodyDef& body, P2Geometry&& geometry, const P2ShapeDef& shape)
		{
			const P2PartPlan part{ std::move(geometry), shape, body.useContactRule, (body.type == P2Static) };
			return create(body, { &part, 1 });
		}

		P2BodyID P2WorldDetail::create(const P2BodyDef& body, const std::span<const P2PartPlan> parts, const bool dragAnchor)
		{
			ensureEditable();
			const auto def = MakeBodyDef(body);
			bodies.checkCapacity(1, dragAnchor);
			shapes.checkCapacity(parts.size());
			const uint32 index = bodies.acquireUnchecked(dragAnchor);
			auto& slot = bodies.data[index];
			slot.handle = b2CreateBody(handle, &def);
			if (B2_IS_NULL(slot.handle))
			{
				bodies.release(index);
				throw Error{ "P2World: could not create a body." };
			}

			const P2BodyID id = bodies.id(epoch, index);
			try
			{
				slot.dragAnchor = dragAnchor;
				if (not dragAnchor)
				{
					bodyKeys.emplace(b2StoreBodyId(slot.handle), P2IDAccess::Key(id));
				}
				slot.useContactRule = body.useContactRule;
				for (const auto& part : parts)
				{
					attach(id, part, (parts.size() == 1));
				}
				if (1 < parts.size())
				{
					b2Body_UpdateMassFromShapes(slot.handle);
				}
				if ((body.type == P2Dynamic) && !(0 < b2Body_GetMass(slot.handle)))
				{
					throw Error{ "P2World: a dynamic body requires positive mass." };
				}
			}
			catch (...)
			{
				destroyBody(index);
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

		uint32 P2WorldDetail::acquireComposite(const P2Geometry& geometry, const size_t count)
		{
			if (freeComposite == P2End)
			{
				composites.emplace_back();
				freeComposite = static_cast<uint32>(composites.size() - 1);
			}

			const uint32 index = freeComposite;
			auto& instance = composites[index];
			if (1 < count)
			{
				instance.children.reserve(count);
			}
			if (const auto* polygon = std::get_if<P2Geometry::PolygonData>(&geometry.value))
			{
				instance.polygon = *polygon;
			}
			else
			{
				instance.chain = std::get<P2Geometry::ChainData>(geometry.value);
			}
			freeComposite = instance.nextFree;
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
			if (slot.composite != P2End)
			{
				auto& instance = composites[slot.composite];
				instance.polygon.reset();
				instance.chain.reset();
				instance.children.clear();
				instance.nextFree = freeComposite;
				freeComposite = slot.composite;
			}
			shapes.release(index);
		}

		P2ShapeID P2WorldDetail::addShape(const P2BodyID body, P2Geometry&& geometry, const P2ShapeDef& shape)
		{
			const auto bodyHandle = editable(body);
			shapes.checkCapacity();
			const auto& parent = bodies.data[P2IDAccess::Index(body)];
			const bool isStatic = (b2Body_GetType(bodyHandle) == b2_staticBody);
			return attach(body, P2PartPlan{ std::move(geometry), shape, parent.useContactRule, isStatic }, true);
		}

		P2ShapeID P2WorldDetail::attach(const P2BodyID body, const P2PartPlan& part, const bool updateMass)
		{
			auto& parent = bodies.data[P2IDAccess::Index(body)];
			const auto bodyHandle = parent.handle;
			const auto& geometry = part.geometry;
			const size_t count = geometry.numChildren();
			auto def = part.def;
			def.updateBodyMass = (updateMass && (count == 1));

			const uint32 index = shapes.acquireUnchecked();
			auto& slot = shapes.data[index];
			b2ShapeId pending{};
			try
			{
				if (std::holds_alternative<P2Geometry::PolygonData>(geometry.value)
					|| std::holds_alternative<P2Geometry::ChainData>(geometry.value))
				{
					slot.composite = acquireComposite(geometry, count);
				}

				for (uint32 child = 0; child < count; ++child)
				{
					// A 16-bit native generation can wrap while an old End event is still pending.
					for (int32 attempt = 0; ; ++attempt)
					{
						pending = geometry.create(bodyHandle, def, child);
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

					if (0.0f <= part.restitutionThreshold)
					{
						s3d_P2SetRestitutionThreshold(pending, part.restitutionThreshold);
					}
					if (child == 0)
					{
						slot.handle = pending;
					}
					if (1 < count)
					{
						composites[slot.composite].children.push_back(pending);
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
				if (updateMass && (1 < count))
				{
					// Clear Box2D's dirty mass flag after rolling back a batch.
					b2Body_UpdateMassFromShapes(bodyHandle);
				}
				releaseShape(index);
				throw;
			}

			if (updateMass && (1 < count))
			{
				b2Body_UpdateMassFromShapes(bodyHandle);
			}
			slot.ownerKey = P2IDAccess::Key(body);
			slot.tag = part.tag;
			slot.type = geometry.type();
			slot.isSensor = def.isSensor;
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
			++parent.shapeCount;
			return shapes.id(epoch, index);
		}

		void P2WorldDetail::destroyBody(const uint32 bodyIndex) noexcept
		{
			auto& slot = bodies.data[bodyIndex];
			if (queryDepth)
			{
				// A destructor cannot throw or mutate the tree being traversed.
				slot.setNextFree(pendingDestroy);
				pendingDestroy = bodyIndex;
				return;
			}
			while (slot.firstJoint != P2End)
			{
				destroyJoint(slot.firstJoint, true);
			}
			if (slot.targetIndex != P2End)
			{
				removeTarget(slot);
			}
			b2DestroyBody(slot.handle);
			if (not slot.dragAnchor)
			{
				bodyKeys.erase(b2StoreBodyId(slot.handle));
			}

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
			bodies.release(bodyIndex);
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

	P2WorldCapacity P2World::getCapacityHint() const
	{
		const auto& w = world();
		const auto peak = b2World_GetMaxCapacity(w.handle);
		// Box2D samples before finding new pairs. Include contacts from the latest step.
		const auto current = b2World_GetCounters(w.handle);
		P2WorldCapacity hint;
		hint.m_staticShapes = peak.staticShapeCount;
		hint.m_dynamicShapes = peak.dynamicShapeCount;
		hint.m_staticBodies = peak.staticBodyCount;
		hint.m_dynamicBodies = peak.dynamicBodyCount;
		hint.m_contacts = std::max(peak.contactCount, current.contactCount);
		hint.m_arenaBytes = peak.arenaByteCount;

		// The slot pools retain their high-water marks. A part may have several children,
		// including kinematic shapes not counted in Box2D's dynamic tree.
		hint.m_bodies = w.bodies.data.size();
		hint.m_parts = w.shapes.data.size();
		hint.m_children = std::max({ hint.m_parts, w.shapeIndices.size(),
			(static_cast<size_t>(peak.staticShapeCount) + peak.dynamicShapeCount) });
		hint.m_composites = w.composites.size();
		hint.m_joints = w.joints.data.size();
		hint.m_targets = w.targets.capacity();
		hint.m_contactBegins = w.contactBegins.capacity();
		hint.m_contactEnds = w.contactEnds.capacity();
		hint.m_sensorBegins = w.sensorBegins.capacity();
		hint.m_sensorEnds = w.sensorEnds.capacity();
		hint.m_hits = w.hits.capacity();
		return hint;
	}

	size_t P2World::numBodies() const
	{
		return world().bodyKeys.size();
	}

	Optional<P2BodyRef> P2World::findBody(const P2BodyID id) const
	{
		if (m_detail && m_detail->valid(id) && !m_detail->bodies.data[detail::P2IDAccess::Index(id)].dragAnchor)
		{
			// Construct the copy-only view directly in the result, avoiding a second shared_ptr retain/release.
			return Optional<P2BodyID>{ id }.transform([this](const P2BodyID bodyID)
			{
				return P2BodyRef{ m_detail->state, bodyID };
			});
		}
		return none;
	}

	Optional<P2Shape> P2World::findShape(const P2ShapeID id) const
	{
		if (m_detail && m_detail->valid(id))
		{
			return P2Shape{ m_detail->state, id };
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

	P2Body P2World::createCircle(const P2BodyType type, const Vec2 center, const double r, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = center }, Circle{ 0, 0, r }, def);
	}

	P2Body P2World::createRect(const P2BodyType type, const Vec2 center, const SizeF size, const P2ShapeDef& def)
	{
		return createBody({ .type = type, .pos = center }, RectF{ (-size * 0.5), size }, def);
	}

	P2Body P2World::createBody(const P2BodyDef& body)
	{
		auto& w = world();
		return P2Body{ w.state, w.create(body, {}) };
	}

	P2Body P2World::createBody(const P2BodyDef& body, const std::span<const P2BodyPart> parts)
	{
		auto& w = world();
		w.ensureEditable();
		// Validate the full batch before reserving a native body or mutating the broad phase.
		boost::container::small_vector<detail::P2PartPlan, 4> plans;
		plans.reserve(parts.size());
		for (const auto& part : parts)
		{
			std::visit([&](const auto& geometry)
			{
				plans.emplace_back(detail::P2Geometry{ geometry }, part.shape, body.useContactRule, (body.type == P2Static));
			}, part.geometry);
		}
		return P2Body{ w.state, w.create(body, { plans.data(), plans.size() }) };
	}

	P2Body P2World::createBody(const P2BodyDef& body, const std::initializer_list<P2BodyPart> parts)
	{
		return createBody(body, std::span<const P2BodyPart>{ parts.begin(), parts.size() });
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
