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

# include "P2WorldDetail.hpp"
# include <Siv3D/ScopeExit.hpp>
# include <cmath>

namespace s3d
{
	namespace detail
	{
		struct P2EventCodec
		{
			[[nodiscard]]
			static P2ContactID Store(const uint32 epoch, const b2ContactId native) noexcept
			{
				P2ContactID result;
				result.m_world = epoch;
				b2StoreContactId(native, result.m_values);
				return result;
			}

			[[nodiscard]]
			static b2ContactId Load(const uint32 epoch, P2ContactID id) noexcept
			{
				return (id.m_world == epoch) ? b2LoadContactId(id.m_values) : b2_nullContactId;
			}
		};
	}

	namespace
	{
		using detail::P2EventCodec;
		using detail::P2WorldDetail;

		[[nodiscard]]
		P2FilterContext MakePair(const P2WorldDetail& world, const b2ShapeId a, const b2ShapeId b) noexcept
		{
			return{ world.info(a), world.info(b) };
		}

		// These callbacks may run on multiple workers. The lookup tables are frozen for the entire step.
		bool CustomFilter(const b2ShapeId a, const b2ShapeId b, void* const context) noexcept
		{
			const auto& world = *static_cast<const P2WorldDetail*>(context);
			return world.customFilter(MakePair(world, a, b));
		}

		void PreSolve(const b2ShapeId a, const b2ShapeId b, b2Manifold* const manifold, void* const context) noexcept
		{
			const auto& world = *static_cast<const P2WorldDetail*>(context);
			const auto normal = manifold->normal;
			const P2ContactContext contact{ { MakePair(world, a, b), { normal.x, normal.y } }, none };
			if (not world.contactRule(contact))
			{
				manifold->pointCount = 0;
			}
		}

		bool PreContinuous(const b2ShapeId a, const b2ShapeId b, const b2Pos point, const b2Vec2 normal, void* const context) noexcept
		{
			const auto& world = *static_cast<const P2WorldDetail*>(context);
			const P2ContactContext contact{ { MakePair(world, a, b), { normal.x, normal.y } }, Vec2{ point.x, point.y } };
			return world.contactRule(contact);
		}

		template <class T, class Native, class Convert>
		void ConvertArray(Array<T>& dst, const Native* const src, const int32 count, const Convert& convert)
		{
			dst.clear();
			dst.reserve(static_cast<size_t>(count));

			for (int32 i = 0; i < count; ++i)
			{
				dst.push_back(convert(src[i]));
			}
		}

		[[nodiscard]]
		double HitNormalImpulse(const b2ContactId id) noexcept
		{
			// Box2D permits an expired contact ID even in a hit event. Keep the speed and position.
			if (not b2Contact_IsValid(id))
			{
				return 0.0;
			}

			// The hit position represents the fastest point. The impulse covers the whole manifold.
			const auto data = b2Contact_GetData(id);
			double total = 0.0;
			for (int32 i = 0; i < data.manifold.pointCount; ++i)
			{
				total += data.manifold.points[i].totalNormalImpulse;
			}
			return total;
		}

		[[nodiscard]]
		P2Contact MakeContact(const P2WorldDetail& world, const b2ContactData& data, const P2FilterContext& pair)
		{
			const b2Manifold& m = data.manifold;
			P2Contact contact;
			contact.a = pair.a;
			contact.b = pair.b;
			contact.normal = { m.normal.x, m.normal.y };
			contact.contactID = P2EventCodec::Store(world.epoch, data.contactId);
			contact.pointCount = m.pointCount;
			contact.rollingImpulse = m.rollingImpulse;

			// Post-step anchors are relative to the center of mass, in world axes.
			// Match the hit-event convention by preferring a stationary reference.
			const b2BodyId bodyB = b2Shape_GetBody(data.shapeIdB);
			const bool useB = (b2Body_GetType(bodyB) == b2_staticBody);
			const b2Pos center = b2Body_GetWorldCenter(useB ? bodyB : b2Shape_GetBody(data.shapeIdA));

			for (int32 i = 0; i < m.pointCount; ++i)
			{
				const b2ManifoldPoint& p = m.points[i];
				const b2Vec2 anchor = (useB ? p.anchorB : p.anchorA);
				const Vec2 point = (Vec2{ center.x, center.y } + Vec2{ anchor.x, anchor.y });
				contact.points[i] = { point, p.separation, p.normalImpulse, p.tangentImpulse, p.totalNormalImpulse, p.id, p.persisted };
			}

			return contact;
		}

		template <class Id, class GetData>
		void GetContacts(P2WorldDetail& world, const Id id, const int32 capacity, const GetData getData,
			Array<P2Contact>& dst, const P2ShapeID* const part = nullptr)
		{
			if (capacity == 0)
			{
				dst.clear();
				return;
			}

			auto& buffer = world.contactScratch;
			if (buffer.size() < static_cast<size_t>(capacity))
			{
				buffer.resize(static_cast<size_t>(capacity));
			}

			const int32 count = getData(id, buffer.data(), capacity);
			dst.clear();
			if (not part)
			{
				dst.reserve(static_cast<size_t>(count));
			}
			for (int32 i = 0; i < count; ++i)
			{
				const auto& data = buffer[i];
				const auto pair = MakePair(world, data.shapeIdA, data.shapeIdB);
				if (!part || (pair.a.shape == *part) || (pair.b.shape == *part))
				{
					dst.push_back(MakeContact(world, data, pair));
				}
			}
		}

		template <class Event>
		void Dispatch(P2WorldDetail& world, const std::span<const Event> events, FunctionRef<void(const Event&)> f)
		{
			// A callback can release the scene containing the world. Keep the entire range alive.
			const auto lifetime = world.shared_from_this();
			++world.dispatchDepth;
			const ScopeExit restore{ [&world]() noexcept { --world.dispatchDepth; } };

			for (const auto& event : events)
			{
				f(event);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Physics callbacks and event snapshots
	//
	////////////////////////////////////////////////////////////////

	void detail::P2WorldDetail::installCallbacks()
	{
		if (customFilter)
		{
			b2World_SetCustomFilterCallback(handle, CustomFilter, this);
		}

		if (contactRule)
		{
			b2World_SetPreSolveCallback(handle, PreSolve, PreContinuous, this);
		}
	}

	void detail::P2WorldDetail::collectEvents(Array<P2MoveEvent>* const moves)
	{
		const b2ContactEvents contacts = b2World_GetContactEvents(handle);
		const b2SensorEvents sensors = b2World_GetSensorEvents(handle);

		const auto contactEvent = [this](const auto& event)
		{
			return P2ContactEvent{ MakePair(*this, event.shapeIdA, event.shapeIdB), P2EventCodec::Store(epoch, event.contactId) };
		};
		const auto sensorEvent = [this](const auto& event)
		{
			return P2SensorEvent{ info(event.sensorShapeId), info(event.visitorShapeId) };
		};

		ConvertArray(contactBegins, contacts.beginEvents, contacts.beginCount, contactEvent);
		ConvertArray(contactEnds, contacts.endEvents, contacts.endCount, contactEvent);
		ConvertArray(sensorBegins, sensors.beginEvents, sensors.beginCount, sensorEvent);
		ConvertArray(sensorEnds, sensors.endEvents, sensors.endCount, sensorEvent);
		ConvertArray(hits, contacts.hitEvents, contacts.hitCount, [this](const b2ContactHitEvent& event)
		{
			return P2HitEvent{
				{ MakePair(*this, event.shapeIdA, event.shapeIdB), { event.normal.x, event.normal.y } },
				P2EventCodec::Store(epoch, event.contactId),
				{ event.point.x, event.point.y }, event.approachSpeed, HitNormalImpulse(event.contactId) };
		});

		if (moves)
		{
			const b2BodyEvents bodyEvents = b2World_GetBodyEvents(handle);
			moves->clear();
			moves->reserve(static_cast<size_t>(bodyEvents.moveCount));
			for (int32 i = 0; i < bodyEvents.moveCount; ++i)
			{
				const auto& event = bodyEvents.moveEvents[i];
				const auto id = bodyID(event.bodyId);
				if (id.worldID() == 0) // Internal drag anchor
				{
					continue;
				}
				const auto& [p, q] = event.transform;
				moves->push_back({ id, { p.x, p.y },
					std::atan2(static_cast<double>(q.s), static_cast<double>(q.c)), event.fellAsleep });
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Contact queries
	//
	////////////////////////////////////////////////////////////////

	Optional<P2Contact> detail::P2WorldDetail::getContact(const P2ContactID id) const
	{
		const b2ContactId nativeID = P2EventCodec::Load(epoch, id);
		if (B2_IS_NULL(nativeID) || (not b2Contact_IsValid(nativeID)))
		{
			return none;
		}

		const auto data = b2Contact_GetData(nativeID);
		return MakeContact(*this, data, MakePair(*this, data.shapeIdA, data.shapeIdB));
	}

	void P2BodyRef::getContacts(Array<P2Contact>& dst) const
	{
		auto& w = world();
		const auto body = w.native(m_id);
		GetContacts(w, body, b2Body_GetContactCapacity(body), b2Body_GetContactData, dst);
	}

	void P2Shape::getContacts(Array<P2Contact>& dst) const
	{
		auto& w = world();
		const auto& part = w.part(m_id);
		if (1 < w.children(part).size())
		{
			// Box2D walks the body's contact list for each shape query. Visit it just once.
			const auto& body = w.bodies.data[detail::P2IDAccess::Index(part.ownerKey)];
			GetContacts(w, body.handle, b2Body_GetContactCapacity(body.handle), b2Body_GetContactData, dst,
				((body.first == body.last) ? nullptr : &m_id));
			return;
		}
		GetContacts(w, part.handle, b2Shape_GetContactCapacity(part.handle), b2Shape_GetContactData, dst);
	}

	void P2Shape::getOverlaps(Array<P2ShapeInfo>& dst) const
	{
		auto& w = world();
		const auto children = w.children(w.part(m_id));
		dst.clear();
		auto& buffer = w.overlapScratch;
		for (const auto child : children)
		{
			const int32 capacity = b2Shape_GetSensorCapacity(child);
			if (capacity == 0)
			{
				continue;
			}
			if (buffer.size() < static_cast<size_t>(capacity))
			{
				buffer.resize(static_cast<size_t>(capacity));
			}

			const int32 count = b2Shape_GetSensorData(child, buffer.data(), capacity);
			for (int32 i = 0; i < count; ++i)
			{
				dst.push_back(w.info(buffer[i]));
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	P2BodyIDPair, P2FilterContext, P2ContactPair, P2ContactContext
	//
	////////////////////////////////////////////////////////////////

	bool P2BodyIDPair::isPair(const P2BodyID first, const P2BodyID second) const noexcept
	{
		return (((a == first) && (b == second))
			|| ((a == second) && (b == first)));
	}

	P2BodyID P2BodyIDPair::otherBody(const P2BodyID body) const noexcept
	{
		if (a == body)
		{
			return b;
		}

		return (b == body) ? a : P2BodyID{};
	}

	bool P2FilterContext::isPair(const P2BodyID first, const P2BodyID second) const noexcept
	{
		return P2BodyIDPair{ a.body, b.body }.isPair(first, second);
	}

	P2BodyID P2FilterContext::otherBody(const P2BodyID body) const noexcept
	{
		return P2BodyIDPair{ a.body, b.body }.otherBody(body);
	}

	Vec2 P2ContactPair::normalFrom(const P2BodyID body) const noexcept
	{
		if (a.body == body)
		{
			return normal;
		}

		return (b.body == body) ? -normal : Vec2{ 0, 0 };
	}

	bool P2ContactContext::isContinuous() const noexcept
	{
		return continuousPoint.has_value();
	}

	////////////////////////////////////////////////////////////////
	//
	//	P2StepEvents
	//
	////////////////////////////////////////////////////////////////

	P2StepEvents::P2StepEvents(detail::P2WorldDetail& world) noexcept
		: m_world{ &world } {}

	std::span<const P2ContactEvent> P2StepEvents::contactBegins() const noexcept
	{
		return m_world->contactBegins;
	}

	std::span<const P2ContactEvent> P2StepEvents::contactEnds() const noexcept
	{
		return m_world->contactEnds;
	}

	std::span<const P2HitEvent> P2StepEvents::hits() const noexcept
	{
		return m_world->hits;
	}

	std::span<const P2SensorEvent> P2StepEvents::sensorBegins() const noexcept
	{
		return m_world->sensorBegins;
	}

	std::span<const P2SensorEvent> P2StepEvents::sensorEnds() const noexcept
	{
		return m_world->sensorEnds;
	}

	void P2StepEvents::forEachContactBegin(FunctionRef<void(const P2ContactEvent&)> f) const
	{
		Dispatch(*m_world, contactBegins(), f);
	}

	void P2StepEvents::forEachContactEnd(FunctionRef<void(const P2ContactEvent&)> f) const
	{
		Dispatch(*m_world, contactEnds(), f);
	}

	void P2StepEvents::forEachHit(FunctionRef<void(const P2HitEvent&)> f) const
	{
		Dispatch(*m_world, hits(), f);
	}

	void P2StepEvents::forEachSensorBegin(FunctionRef<void(const P2SensorEvent&)> f) const
	{
		Dispatch(*m_world, sensorBegins(), f);
	}

	void P2StepEvents::forEachSensorEnd(FunctionRef<void(const P2SensorEvent&)> f) const
	{
		Dispatch(*m_world, sensorEnds(), f);
	}
}
