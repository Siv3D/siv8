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
# include "P2Box2D.h"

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

	float detail::P2RestitutionThreshold(const P2Surface& surface)
	{
		if (not surface.restitutionThreshold)
		{
			return -1.0f;
		}
		if (*surface.restitutionThreshold < 0)
		{
			throw Error{ "Physics2D: restitutionThreshold must be non-negative." };
		}
		return static_cast<float>(*surface.restitutionThreshold);
	}

	P2Surface P2ShapeRef::getSurface() const
	{
		const auto handle = world().part(m_id).handle;
		const auto material = b2Shape_GetSurfaceMaterial(handle);
		const float threshold = s3d_P2GetRestitutionThreshold(handle);
		return{ material.friction, material.restitution, material.rollingResistance, material.tangentSpeed,
			material.userMaterialId, ((threshold < 0) ? none : Optional<double>{ threshold }) };
	}

	void P2ShapeRef::setSurface(const P2Surface& surface)
	{
		auto& w = world();
		const auto& slot = w.editablePart(m_id);
		const auto material = detail::P2MakeSurface(surface);
		const float threshold = detail::P2RestitutionThreshold(surface);
		const auto current = b2Shape_GetSurfaceMaterial(slot.handle);
		if ((current.friction == material.friction) && (current.restitution == material.restitution)
			&& (current.rollingResistance == material.rollingResistance) && (current.tangentSpeed == material.tangentSpeed)
			&& (current.userMaterialId == material.userMaterialId)
			&& (s3d_P2GetRestitutionThreshold(slot.handle) == threshold))
		{
			return;
		}

		const auto children = w.children(slot);
		for (const auto child : children)
		{
			b2Shape_SetSurfaceMaterial(child, &material);
			s3d_P2SetRestitutionThreshold(child, threshold);
		}

		// Walk the body's contacts once, even on terrain with many children.
		const auto filter = w.partFilter(m_id, slot);
		s3d_P2RefreshSurfaceContacts(&filter);
	}
}
