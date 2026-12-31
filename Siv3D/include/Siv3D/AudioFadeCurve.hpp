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
# include "Types.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AudioFadeCurve
	//
	////////////////////////////////////////////////////////////////

	/// @brief クロスフェードの音量変化を指定します。
	enum class AudioFadeCurve : uint8
	{
		/// @brief 両方の音量を直線的に変化させます。同じ音を含むアレンジの切り替えに適しています。
		Linear,

		/// @brief 異なる曲の切り替えで中間の音量感の低下を抑えます。同じ音が重なると音量が大きくなることがあります。
		EqualPower,
	};
}
