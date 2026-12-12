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
# include "P2Wake.h"

namespace s3d
{
	b2SurfaceMaterial detail::P2MakeSurface(const P2Surface& surface)
	{
		if ((surface.friction < 0) || (surface.restitution < 0) || (surface.rollingResistance < 0))
		{
			throw Error{ "Physics2D: friction, restitution and rolling resistance must be non-negative." };
		}

		auto material = b2DefaultSurfaceMaterial();
		material.friction = static_cast<float>(surface.friction);
		material.restitution = static_cast<float>(surface.restitution);
		material.rollingResistance = static_cast<float>(surface.rollingResistance);
		material.tangentSpeed = static_cast<float>(surface.tangentSpeed);
		material.userMaterialId = surface.materialID;
		return material;
	}

	P2Surface P2Shape::getSurface() const
	{
		const auto material = b2Shape_GetSurfaceMaterial(world().part(m_id).handle);
		return{ material.friction, material.restitution, material.rollingResistance, material.tangentSpeed, material.userMaterialId };
	}

	void P2Shape::setSurface(const P2Surface& surface)
	{
		auto& w = world();
		const auto& slot = w.editablePart(m_id);
		const auto material = detail::P2MakeSurface(surface);
		const auto current = b2Shape_GetSurfaceMaterial(slot.handle);
		if ((current.friction == material.friction) && (current.restitution == material.restitution)
			&& (current.rollingResistance == material.rollingResistance) && (current.tangentSpeed == material.tangentSpeed)
			&& (current.userMaterialId == material.userMaterialId))
		{
			return;
		}

		const auto children = w.children(slot);
		for (const auto child : children)
		{
			b2Shape_SetSurfaceMaterial(child, &material);
		}

		// Walk the body's contacts once, even on terrain with many children.
		constexpr s3d_P2SamePart samePart = [](const b2ShapeId child, const void* context) noexcept
		{
			const auto& part = *static_cast<const P2Shape*>(context);
			return (part.m_state->world->info(child).shape == part.m_id);
		};
		s3d_P2RefreshSurfaceContacts(slot.handle, ((children.size() == 1) ? nullptr : samePart), this);
	}
}
