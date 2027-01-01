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
# include <Siv3D/LineCap.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		bool DrawPins(const Vec2 a, const Vec2 b, const double width, const ColorF& color)
		{
			const double radius = (2 * width);
			const double distanceSq = a.distanceFromSq(b);
			Circle{ a, radius }.draw(color);
			if (distanceSq <= (width * width))
			{
				return false;
			}

			Circle{ b, radius }.draw(color);
			return ((4 * radius * radius) < distanceSq);
		}

		void DrawLink(const Vec2 a, const Vec2 b, const double width, const ColorF& color)
		{
			if (DrawPins(a, b, width, color))
			{
				Line{ a, b }.stretched(-2 * width).draw(width, color);
			}
		}

		void DrawRail(const b2WorldTransform frame, const Vec2 b, const double lower, const double upper,
			const double width, const ColorF& color)
		{
			const Vec2 origin{ frame.p.x, frame.p.y };
			const Vec2 axis{ frame.q.c, frame.q.s };
			const Vec2 tick = (axis.rotated90() * (3 * width));
			const Vec2 start = (origin + axis * lower);
			const Vec2 end = (origin + axis * upper);
			Line{ (start - tick), (start + tick) }.draw(LineCap::Flat, LineCap::Flat, width, color);
			if (lower < upper)
			{
				Line{ start, end }.draw(LineCap::Flat, LineCap::Flat, width, color);
				Line{ (end - tick), (end + tick) }.draw(LineCap::Flat, LineCap::Flat, width, color);
			}
			Circle{ b, (2 * width) }.draw(color);
		}
	}

	namespace detail
	{
		void P2WorldDetail::initJoint(b2JointDef& def, const P2BodyID a, const P2BodyID b,
			const Vec2 anchorA, const Vec2 anchorB, const bool collideConnected, const Vec2 axis) const
		{
			ensureEditable();
			joints.checkCapacity();
			def.bodyIdA = native(a);
			def.bodyIdB = native(b);
			if ((a == b) || ((b2Body_GetType(def.bodyIdA) != b2_dynamicBody)
				&& (b2Body_GetType(def.bodyIdB) != b2_dynamicBody)))
			{
				throw Error{ "Physics2D: a joint requires two distinct bodies, including at least one dynamic body." };
			}
			if (axis.isZero())
			{
				throw Error{ "Physics2D: a joint axis cannot be zero." };
			}

			// Matching world frames make the initial angle zero even when the bodies have different rotations.
			const auto q = b2MakeRotFromUnitVector(P2Vector(axis.normalized()));
			def.localFrameA = b2InvMulWorldTransforms(b2Body_GetTransform(def.bodyIdA), { P2Vector(anchorA), q });
			def.localFrameB = b2InvMulWorldTransforms(b2Body_GetTransform(def.bodyIdB), { P2Vector(anchorB), q });
			def.collideConnected = collideConnected;
		}

		P2JointID P2WorldDetail::addJoint(const P2BodyID a, const P2BodyID b, const b2JointId handleID)
		{
			if (B2_IS_NULL(handleID))
			{
				throw Error{ "Physics2D: could not create a joint." };
			}
			uint32 index;
			try
			{
				index = joints.acquireUnchecked();
			}
			catch (...)
			{
				b2Joint_SetCollideConnected(handleID, true);
				b2DestroyJoint(handleID);
				throw;
			}

			auto& slot = joints.data[index];
			slot.handle = handleID;
			const auto attachLink = [&](P2JointLink& link, const uint32 body)
			{
				auto& first = bodies.data[body].firstJoint;
				link.body = body;
				link.next = first;
				if (first != P2End)
				{
					joints.data[first].link(body).previous = index;
				}
				first = index;
			};
			attachLink(slot.a, P2IDAccess::Index(a));
			attachLink(slot.b, P2IDAccess::Index(b));
			b2Joint_WakeBodies(handleID);
			return joints.id(epoch, index);
		}

		void P2WorldDetail::destroyJoint(const uint32 index, const bool removingBody) noexcept
		{
			auto& slot = joints.data[index];
			if (queryDepth)
			{
				slot.setNextFree(pendingJoint);
				pendingJoint = index;
				return;
			}

			const auto unlink = [&](const P2JointLink& link)
			{
				if (link.previous == P2End)
				{
					bodies.data[link.body].firstJoint = link.next;
				}
				else
				{
					joints.data[link.previous].link(link.body).next = link.next;
				}
				if (link.next != P2End)
				{
					joints.data[link.next].link(link.body).previous = link.previous;
				}
			};
			unlink(slot.a);
			unlink(slot.b);
			const uint32 a = slot.a.body;
			const auto& bodyA = bodies.data[a];
			if (!removingBody && !bodyA.dragAnchor)
			{
				// Destroy alone does not put stationary, overlapping shapes back in the broad-phase move set.
				b2Joint_SetCollideConnected(slot.handle, true);
			}
			b2DestroyJoint(slot.handle);
			joints.release(index);
			if (bodyA.dragAnchor)
			{
				destroyBody(a);
			}
		}
	}

	size_t P2World::numJoints() const
	{
		return world().joints.count;
	}

	Optional<P2JointRef> P2World::findJoint(const P2JointID id) const
	{
		if (m_detail && m_detail->valid(id))
		{
			// Construct the copy-only view directly in the result, avoiding a second shared_ptr retain/release.
			return Optional<P2JointID>{ id }.transform([this](const P2JointID jointID)
			{
				return P2JointRef{ m_detail->state, jointID };
			});
		}
		return none;
	}

	P2JointRef::P2JointRef(const std::shared_ptr<detail::P2WorldState>& state, const P2JointID id) noexcept
		: m_id{ id }
		, m_state{ state } {}

	detail::P2WorldDetail& P2JointRef::world() const
	{
		if (!m_state || !m_state->world)
		{
			throw Error{ "P2Joint: the handle is empty or the world no longer exists." };
		}
		return *m_state->world;
	}

	P2JointID P2JointRef::id() const noexcept
	{
		return m_id;
	}

	bool P2JointRef::isValid() const noexcept
	{
		return (m_state && m_state->world && m_state->world->valid(m_id));
	}

	P2BodyID P2JointRef::getBodyA() const
	{
		const auto& w = world();
		const auto index = w.joint(m_id).a.body;
		const auto& body = w.bodies.data[index];
		return (body.dragAnchor ? P2BodyID{} : w.bodies.id(w.epoch, index));
	}

	P2BodyID P2JointRef::getBodyB() const
	{
		const auto& w = world();
		const auto index = w.joint(m_id).b.body;
		return w.bodies.id(w.epoch, index);
	}

	Vec2 P2JointRef::getAnchorA() const
	{
		const auto joint = world().native(m_id);
		const auto p = b2Body_GetWorldPoint(b2Joint_GetBodyA(joint), b2Joint_GetLocalFrameA(joint).p);
		return{ p.x, p.y };
	}

	Vec2 P2JointRef::getAnchorB() const
	{
		const auto joint = world().native(m_id);
		const auto p = b2Body_GetWorldPoint(b2Joint_GetBodyB(joint), b2Joint_GetLocalFrameB(joint).p);
		return{ p.x, p.y };
	}

	Vec2 P2JointRef::getReactionForce() const
	{
		const auto force = b2Joint_GetConstraintForce(world().native(m_id));
		return{ force.x, force.y };
	}

	double P2JointRef::getReactionTorque() const
	{
		return b2Joint_GetConstraintTorque(world().native(m_id));
	}

	bool P2JointRef::getCollideConnected() const
	{
		return b2Joint_GetCollideConnected(world().native(m_id));
	}

	void P2JointRef::setCollideConnectedImpl(const bool enabled)
	{
		const auto joint = world().editable(m_id);
		if (enabled != b2Joint_GetCollideConnected(joint))
		{
			b2Joint_SetCollideConnected(joint, enabled);
			b2Joint_WakeBodies(joint);
		}
	}

	const P2JointRef& P2JointRef::draw(const ColorF& color) const&
	{
		return draw(1.0, color);
	}

	const P2JointRef& P2JointRef::draw(const double thickness, const ColorF& color) const&
	{
		if (thickness <= 0)
		{
			return *this;
		}

		const auto& w = world();
		const auto& joint = w.joint(m_id);
		const auto id = joint.handle;
		const auto& bodyA = w.bodies.data[joint.a.body];
		const auto bodyB = w.bodies.data[joint.b.body].handle;
		const auto p = b2Body_GetWorldPoint(bodyB, b2Joint_GetLocalFrameB(id).p);
		const Vec2 b{ p.x, p.y };
		if (bodyA.dragAnchor)
		{
			// The target may have moved since the most recent physics step.
			const auto target = w.targets[bodyA.targetIndex].transform.p;
			DrawLink({ target.x, target.y }, b, thickness, color);
			return *this;
		}

		const auto frame = b2MulWorldTransforms(b2Body_GetTransform(bodyA.handle), b2Joint_GetLocalFrameA(id));
		const auto type = b2Joint_GetType(id);
		if ((type == b2_prismaticJoint) && b2PrismaticJoint_IsLimitEnabled(id))
		{
			DrawRail(frame, b, b2PrismaticJoint_GetLowerLimit(id), b2PrismaticJoint_GetUpperLimit(id), thickness, color);
		}
		else if ((type == b2_wheelJoint) && b2WheelJoint_IsLimitEnabled(id))
		{
			DrawRail(frame, b, b2WheelJoint_GetLowerLimit(id), b2WheelJoint_GetUpperLimit(id), thickness, color);
		}
		else
		{
			DrawLink({ frame.p.x, frame.p.y }, b, thickness, color);
		}
		return *this;
	}

	void P2JointRef::draw(const ColorF& color) const&&
	{
		draw(1.0, color);
	}

	void P2JointRef::draw(const double thickness, const ColorF& color) const&&
	{
		draw(thickness, color);
	}

	const P2DistanceJoint& P2DistanceJoint::drawSpring(const SpringStyle& style, const double thickness,
		const ColorF& color, const JoinStyle joinStyle) const&
	{
		if (thickness <= 0)
		{
			return *this;
		}

		const auto& w = world();
		const auto& joint = w.joint(m_id);
		const auto p = b2Body_GetWorldPoint(w.bodies.data[joint.a.body].handle, b2Joint_GetLocalFrameA(joint.handle).p);
		const auto q = b2Body_GetWorldPoint(w.bodies.data[joint.b.body].handle, b2Joint_GetLocalFrameB(joint.handle).p);
		const Vec2 a{ p.x, p.y };
		const Vec2 b{ q.x, q.y };
		if (DrawPins(a, b, thickness, color))
		{
			const double radius = (2 * thickness);
			auto wire = style;
			// A slanted cap would overlap the pin when the lead is shorter than its radius.
			wire.leadLength = Max((0.5 * thickness), (style.leadLength - radius));
			Line{ a, b }.stretched(-radius).drawSpring(wire, thickness, color, joinStyle);
		}
		return *this;
	}

	P2Joint::P2Joint(const std::shared_ptr<detail::P2WorldState>& state, const P2JointID id) noexcept
		: P2JointRef{ state, id } {}

	P2Joint& P2Joint::operator =(P2Joint&& other) noexcept
	{
		if (this != &other)
		{
			reset();
			m_state = std::move(other.m_state);
			m_id = std::exchange(other.m_id, {});
		}
		return *this;
	}

	void P2Joint::reset() noexcept
	{
		if (isValid())
		{
			m_state->world->destroyJoint(detail::P2IDAccess::Index(m_id));
		}
		m_state.reset();
		m_id = {};
	}

	P2DragJoint P2World::createDragJoint(const P2BodyRef& body, const Vec2 anchor, const P2DragJointSettings& settings)
	{
		return createDragJoint(body.id(), anchor, settings);
	}

	P2DragJoint P2World::createDragJoint(const P2BodyID body, const Vec2 anchor, const P2DragJointSettings& settings)
	{
		auto& w = world();
		const auto target = w.editable(body);
		if (b2Body_GetType(target) != b2_dynamicBody)
		{
			throw Error{ "P2World::createDragJoint(): expected a dynamic body." };
		}

		auto def = b2DefaultMotorJointDef();
		def.linearHertz = static_cast<float>(settings.frequency.count());
		def.linearDampingRatio = static_cast<float>(settings.dampingRatio);
		def.maxSpringForce = static_cast<float>(settings.maxForce.value_or(b2Body_GetMass(target) * 12'000.0));
		if ((def.linearHertz <= 0) || (def.linearDampingRatio < 0) || (def.maxSpringForce <= 0))
		{
			throw Error{ "P2World::createDragJoint(): expected positive frequency and force, and non-negative damping." };
		}

		// A private anchor participates in targets but has no public number, move events or body count.
		w.joints.checkCapacity();
		P2Body support{ w.state, w.create({ .type = P2Kinematic, .pos = anchor }, {}, true) };
		support.setTargetTransform(anchor, 0);
		w.initJoint(def.base, support.id(), body, anchor, anchor, false);
		const auto id = w.addJoint(support.id(), body, b2CreateMotorJoint(w.handle, &def));

		// The joint now owns its anchor.
		support.m_state.reset();
		return P2DragJoint{ w.state, id };
	}

	P2DragJoint& P2DragJoint::setTarget(const Vec2 target) &
	{
		auto& w = world();
		w.ensureEditable();
		const auto& joint = w.joint(m_id);
		auto& p = w.targets[w.bodies.data[joint.a.body].targetIndex].transform.p;
		const auto next = detail::P2Vector(target);
		if ((p.x != next.x) || (p.y != next.y))
		{
			p = next;
			b2Joint_WakeBodies(joint.handle);
		}
		return *this;
	}

	Vec2 P2DragJoint::getTarget() const
	{
		const auto& w = world();
		const auto& body = w.bodies.data[w.joint(m_id).a.body];
		const auto& p = w.targets[body.targetIndex].transform.p;
		return{ p.x, p.y };
	}
}
