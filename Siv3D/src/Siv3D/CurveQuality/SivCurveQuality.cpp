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

# include <Siv3D/CurveQuality.hpp>
# include <Siv3D/Graphics2D.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	FromSceneScaling
	//
	////////////////////////////////////////////////////////////////

	CurveQuality CurveQuality::FromSceneScaling(const double s) noexcept
	{
		return CurveQuality{ Graphics2D::GetRMSScaling() * s };
	}
}
