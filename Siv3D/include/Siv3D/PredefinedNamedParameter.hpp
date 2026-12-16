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
# include "NamedParameter.hpp"

namespace s3d::Arg
{
	SIV3D_NAMED_PARAMETER(generator);
	SIV3D_NAMED_PARAMETER(generator0_1);

	/// @brief 予約する容量。size_t で表せる非負の整数を指定します。
	SIV3D_NAMED_PARAMETER(reserve);

	SIV3D_NAMED_PARAMETER(center);
	SIV3D_NAMED_PARAMETER(topLeft);
	SIV3D_NAMED_PARAMETER(topRight);
	SIV3D_NAMED_PARAMETER(bottomLeft);
	SIV3D_NAMED_PARAMETER(bottomRight);
	SIV3D_NAMED_PARAMETER(top);
	SIV3D_NAMED_PARAMETER(bottom);
	SIV3D_NAMED_PARAMETER(left);
	SIV3D_NAMED_PARAMETER(right);
	SIV3D_NAMED_PARAMETER(start);
	SIV3D_NAMED_PARAMETER(end);

	SIV3D_NAMED_PARAMETER(r);
	SIV3D_NAMED_PARAMETER(theta);
	SIV3D_NAMED_PARAMETER(phi);
	SIV3D_NAMED_PARAMETER(y);
	SIV3D_NAMED_PARAMETER(angle);
	SIV3D_NAMED_PARAMETER(offset);
	SIV3D_NAMED_PARAMETER(thickness);
	SIV3D_NAMED_PARAMETER(initialXAxis);

	/// @brief サンプリングレート（Hz）。uint32 で表せる非負の整数を指定します。
	SIV3D_NAMED_PARAMETER(sampleRate);
}
