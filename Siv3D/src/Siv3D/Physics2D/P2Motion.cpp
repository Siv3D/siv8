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

namespace s3d
{
	void detail::P2WorldDetail::prepareTargets(const float timeStep) noexcept
	{
		// Box2D sets a velocity for one step. Recompute it even after arrival to stop the body.
		for (const auto& target : targets)
		{
			const auto body = bodies.data[target.bodyIndex].handle;
			b2Body_SetTargetTransform(body, target.transform, timeStep, false);
		}
	}

	void detail::P2WorldDetail::removeTarget(P2BodySlot& body) noexcept
	{
		const uint32 index = body.targetIndex;
		if (index != (targets.size() - 1))
		{
			targets[index] = targets.back();
			bodies.data[targets[index].bodyIndex].targetIndex = index;
		}
		targets.pop_back();
		body.targetIndex = P2End;

		b2Body_SetLinearVelocity(body.handle, b2Vec2_zero);
		b2Body_SetAngularVelocity(body.handle, 0.0f);
	}

	void P2BodyRef::setTargetTransformImpl(const Vec2 pos, const double angle)
	{
		auto& w = world();
		const auto body = w.editable(m_id);
		auto& slot = w.bodies.data[detail::P2IDAccess::Index(m_id)];
		const b2WorldTransform target{ detail::P2Vector(pos), detail::P2Rotation(angle) };
		if (slot.targetIndex == detail::P2End)
		{
			if ((b2Body_GetType(body) != b2_kinematicBody) || !b2Body_IsEnabled(body))
			{
				throw Error{ "P2Body::setTargetTransform(): expected an enabled kinematic body." };
			}
			w.targets.push_back({ detail::P2IDAccess::Index(m_id), target });
			slot.targetIndex = static_cast<uint32>(w.targets.size() - 1);
		}
		else
		{
			auto& previous = w.targets[slot.targetIndex].transform;
			if ((previous.p.x == target.p.x) && (previous.p.y == target.p.y)
				&& (previous.q.c == target.q.c) && (previous.q.s == target.q.s))
			{
				return;
			}
			previous = target;
		}

		// Wake even for sub-threshold moves, but let an unchanged or motion-locked target sleep.
		b2Body_SetAwake(body, true);
	}

	void P2BodyRef::stopTargetImpl()
	{
		(void)world().takeControl(m_id);
	}

	bool P2BodyRef::hasTarget() const
	{
		const auto& w = world();
		(void)w.native(m_id);
		return (w.bodies.data[detail::P2IDAccess::Index(m_id)].targetIndex != detail::P2End);
	}
}
