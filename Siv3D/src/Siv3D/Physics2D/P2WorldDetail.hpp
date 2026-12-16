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
# include <Siv3D/Physics2D.hpp>
# include <Siv3D/HashMap.hpp>
# include <Siv3D/HashSet.hpp>
# include <Siv3D/Error.hpp>
# include <cmath>
# include "P2Slots.hpp"
# include "P2Box2D.h"

// Match the C library's assert configuration without changing Siv3D's inline definitions.
# if SIV3D_BUILD(RELEASE) && !defined(NDEBUG)
	# define NDEBUG
	# include <box2d/box2d.h>
	# undef NDEBUG
# else
	# include <box2d/box2d.h>
# endif

namespace s3d::detail
{
	// Only this indirection survives the world. Owners and views never keep the simulation alive.
	struct P2WorldState
	{
		P2WorldDetail* world = nullptr;
	};

	struct P2BodySlot
	{
		using ID = P2BodyID;

		b2BodyId handle{};
		uint32 first = P2End;
		uint32 last = P2End;
		uint32 shapeCount = 0;
		uint32 targetIndex = P2End;
		uint32 firstJoint = P2End;
		bool useContactRule = false;
		bool dragAnchor = false;
		// Temporary mark for deduplicating bodies during a query without user callbacks.
		bool listed = false;
	};

	// Index links stay valid when arrays grow. Removing either body only visits its own joints.
	struct P2JointLink
	{
		uint32 body;
		uint32 previous = P2End;
		uint32 next = P2End;
	};

	struct P2JointSlot
	{
		using ID = P2JointID;

		b2JointId handle{};
		P2JointLink a{}, b{};

		[[nodiscard]]
		P2JointLink& link(const uint32 body) noexcept
		{
			return ((body == a.body) ? a : b);
		}
	};

	struct P2Target
	{
		uint32 bodyIndex;
		b2WorldTransform transform;
	};

	struct P2ShapeSlot
	{
		using ID = P2ShapeID;

		b2ShapeId handle{};
		// Retain the original key for End events even after the body slot is reused.
		uint64 ownerKey = 0;
		uint64 tag = 0;
		uint64 createdAt = 0;

		// Part of a body while alive, then part of the pending End list.
		uint32 next = P2End;
		uint32 composite = P2End;
		P2ShapeType type{};
		bool isSensor = false;
		bool retired = false;
	};

	struct P2Child
	{
		uint32 index;
		uint32 child;
	};

	// Polygons and chains share immutable drawing data. A single child fits in P2ShapeSlot.
	struct P2Composite
	{
		std::shared_ptr<const P2PreparedData> polygon;
		std::shared_ptr<const P2ChainData> chain;
		Array<b2ShapeId> children;
		uint32 nextFree = P2End;
	};

	[[nodiscard]]
	b2Circle P2MakeCircle(const Circle& circle);

	[[nodiscard]]
	b2ShapeProxy P2MakeQueryProxy(const P2QueryShape& shape, b2Pos& origin);

	// The native geometry is fully validated before changing the body or its mass.
	struct P2Geometry
	{
		using PolygonData = std::shared_ptr<const P2PreparedData>;
		using ChainData = std::shared_ptr<const P2ChainData>;
		using Value = std::variant<b2Circle, b2Polygon, b2Capsule, b2Segment, PolygonData, ChainData>;
		Value value;

		explicit P2Geometry(const Circle& circle);
		explicit P2Geometry(const RectF& rect);
		explicit P2Geometry(const RoundRect& rect);
		explicit P2Geometry(const P2Capsule& capsule);
		explicit P2Geometry(const Line& line);
		explicit P2Geometry(const Triangle& triangle);
		explicit P2Geometry(const Quad& quad, bool requireConvex = false);
		explicit P2Geometry(const P2PreparedShape& shape);
		explicit P2Geometry(const P2Chain& chain);

		[[nodiscard]]
		P2ShapeType type() const noexcept;

		[[nodiscard]]
		bool isLine() const noexcept
		{
			return std::holds_alternative<b2Segment>(value) || std::holds_alternative<ChainData>(value);
		}

		[[nodiscard]]
		size_t numChildren() const noexcept;

		[[nodiscard]]
		b2ShapeId create(b2BodyId body, const b2ShapeDef& def, uint32 child) const;
	};

	struct P2PartPlan
	{
		P2Geometry geometry;
		b2ShapeDef def;
		uint64 tag;
		float restitutionThreshold;

		P2PartPlan(P2Geometry&& geometry, const P2ShapeDef& shape, bool useContactRule, bool isStatic);
	};

	[[nodiscard]]
	b2SurfaceMaterial P2MakeSurface(const P2Surface& surface);

	[[nodiscard]]
	float P2RestitutionThreshold(const P2Surface& surface);

	// Public densities are kg/m². Box2D computes areas in cm².
	inline constexpr double P2SquareCentimetersPerSquareMeter = 10'000.0;

	[[nodiscard]]
	constexpr float P2Density(const double density) noexcept
	{
		return static_cast<float>(density / P2SquareCentimetersPerSquareMeter);
	}

	[[nodiscard]]
	inline b2Vec2 P2Vector(const Vec2 v) noexcept
	{
		return{ static_cast<float>(v.x), static_cast<float>(v.y) };
	}

	[[nodiscard]]
	inline b2Rot P2Rotation(const double angle) noexcept
	{
		return b2MakeRotFromUnitVector({ static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)) });
	}

	struct P2WorldDetail : std::enable_shared_from_this<P2WorldDetail>
	{
		explicit P2WorldDetail(const P2WorldSettings& settings, P2WorldDetail* replacing = nullptr);
		~P2WorldDetail();
		P2WorldDetail(const P2WorldDetail&) = delete;
		P2WorldDetail& operator =(const P2WorldDetail&) = delete;

		std::shared_ptr<P2WorldState> state = std::make_shared<P2WorldState>();
		P2WorldSettings settings;
		const float timeStep;
		uint32 epoch = 0;
		uint64 updates = 0;
		b2WorldId handle{};
		uint32 dispatchDepth = 0;
		uint32 queryDepth = 0;
		uint32 pendingDestroy = P2End;
		uint32 pendingJoint = P2End;

		P2Slots<P2BodySlot> bodies;
		P2Slots<P2JointSlot> joints;
		P2Slots<P2ShapeSlot> shapes;
		Array<P2Target> targets;
		// The full local key fits in the same map entry as an index and saves a slot read per move.
		HashMap<uint64, uint64> bodyKeys;
		HashMap<uint64, P2Child> shapeIndices;
		Array<P2Composite> composites;
		uint32 freeComposite = P2End;
		uint32 retiredHead = P2End;

		std::function<bool(const P2ContactContext&)> contactRule;
		std::function<bool(const P2FilterContext&)> customFilter;

		Array<P2ContactEvent> contactBegins, contactEnds;
		Array<P2SensorEvent> sensorBegins, sensorEnds;
		Array<P2HitEvent> hits;
		Array<b2ContactData> contactScratch;
		Array<b2ShapeId> overlapScratch;
		Array<b2BodyId> bodyScratch;
		HashSet<uint64> contactPairScratch;

		[[nodiscard]]
		bool valid(const P2BodyID id) const noexcept
		{
			return ((id.worldID() == epoch) && bodies.contains(id));
		}

		[[nodiscard]]
		bool valid(const P2JointID id) const noexcept
		{
			return ((id.worldID() == epoch) && joints.contains(id));
		}

		[[nodiscard]]
		const P2JointSlot& joint(const P2JointID id) const
		{
			if (not valid(id))
			{
				throw Error{ "Physics2D: invalid joint." };
			}
			return joints.data[P2IDAccess::Index(id)];
		}

		[[nodiscard]]
		b2JointId native(const P2JointID id) const
		{
			return joint(id).handle;
		}

		[[nodiscard]]
		b2JointId editable(const P2JointID id) const
		{
			ensureEditable();
			return native(id);
		}

		[[nodiscard]]
		bool valid(const P2ShapeID id) const noexcept
		{
			return ((id.worldID() == epoch) && shapes.contains(id) && !shapes.data[P2IDAccess::Index(id)].retired);
		}

		[[nodiscard]]
		b2BodyId native(const P2BodyID id) const
		{
			if (not valid(id))
			{
				throw Error{ "Physics2D: invalid body." };
			}
			return bodies.data[P2IDAccess::Index(id)].handle;
		}

		[[nodiscard]]
		const P2ShapeSlot& part(const P2ShapeID id) const
		{
			if (not valid(id))
			{
				throw Error{ "Physics2D: invalid shape." };
			}
			return shapes.data[P2IDAccess::Index(id)];
		}

		[[nodiscard]]
		b2BodyId editable(const P2BodyID id) const
		{
			ensureEditable();
			return native(id);
		}

		[[nodiscard]]
		const P2ShapeSlot& editablePart(const P2ShapeID id) const
		{
			ensureEditable();
			return part(id);
		}

		void ensureEditable() const
		{
			if (queryDepth)
			{
				throw Error{ "Physics2D: cannot edit the world during a spatial query." };
			}
		}

		// The caller has validated the body with editable(). Cancelling clears both velocities.
		void cancelTargetIfPresent(const P2BodyID id) noexcept
		{
			if (auto& slot = bodies.data[P2IDAccess::Index(id)]; slot.targetIndex != P2End)
			{
				removeTarget(slot);
			}
		}

		[[nodiscard]]
		b2BodyId takeControl(const P2BodyID id)
		{
			const auto handleID = editable(id);
			cancelTargetIfPresent(id);
			return handleID;
		}

		void prepareTargets() noexcept;
		void removeTarget(P2BodySlot& body) noexcept;
		void teleport(b2BodyId body, b2Vec2 pos, b2Rot rotation);
		void endQuery() noexcept;

		void initJoint(b2JointDef& def, P2BodyID a, P2BodyID b, Vec2 anchorA, Vec2 anchorB, bool collideConnected,
			Vec2 axis = { 1, 0 }) const;
		P2JointID addJoint(P2BodyID a, P2BodyID b, b2JointId handleID);
		void destroyJoint(uint32 index, bool removingBody = false) noexcept;

		[[nodiscard]]
		P2BodyID bodyID(b2BodyId id) const noexcept;
		[[nodiscard]]
		P2ShapeInfo info(b2ShapeId id) const noexcept;
		[[nodiscard]]
		s3d_P2PartFilter partFilter(P2ShapeID id, const P2ShapeSlot& slot) const noexcept;

		P2BodyID create(const P2BodyDef& body, P2Geometry&& geometry, const P2ShapeDef& shape);
		P2BodyID create(const P2BodyDef& body, std::span<const P2PartPlan> parts, bool dragAnchor = false);
		P2ShapeID addShape(P2BodyID body, P2Geometry&& geometry, const P2ShapeDef& shape);
		P2ShapeID attach(P2BodyID body, const P2PartPlan& part, bool updateMass);

		[[nodiscard]]
		std::span<const b2ShapeId> children(const P2ShapeSlot& slot) const noexcept
		{
			if ((slot.composite != P2End) && !composites[slot.composite].children.empty())
			{
				return composites[slot.composite].children;
			}
			return{ &slot.handle, 1 };
		}

		uint32 acquireComposite(const P2Geometry& geometry, size_t count);
		void releaseShape(uint32 index) noexcept;
		void destroyBody(uint32 bodyIndex) noexcept;
		void releaseRetired() noexcept;

		P2StepEvents step(Array<P2MoveEvent>* moves);
		void installCallbacks();
		void collectEvents(Array<P2MoveEvent>* moves);
		[[nodiscard]]
		Optional<P2Contact> getContact(P2ContactID id) const;
	};
}
