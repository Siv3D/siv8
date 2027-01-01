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
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	ShadowQuality
	//
	////////////////////////////////////////////////////////////////

	/// @brief ShadowLayer2D で作る影の品質
	enum class ShadowQuality : uint8
	{
		/// @brief 負荷を抑えます。細線が消えたり、移動やぼかし幅の変化で影が揺れたりすることがあります。
		Fast,

		/// @brief 品質と負荷のバランスを取ります。広くぼかすときは解像度を下げて記録します。
		Balanced,

		/// @brief 細部と動きの滑らかさを優先し、常に等倍で記録します。広くぼかすときは記録後に縮小します。
		High,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, ShadowQuality value);
}
