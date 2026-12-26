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
# include "Concepts.hpp"

namespace s3d
{
	/// @brief 同じ角度の正弦と余弦
	/// @tparam Float 各成分の浮動小数点型
	/// @remark `Math::SinCos` と `FastMath::SinCos` の結果は、正弦、余弦の順で構造化束縛できます。
	template <Concept::FloatingPoint Float>
	struct SinCosResult
	{
		/// @brief 正弦
		Float sin;

		/// @brief 余弦
		Float cos;

		/// @brief 正弦と余弦がそれぞれ等しいかを返します。
		[[nodiscard]]
		constexpr bool operator ==(const SinCosResult&) const = default;
	};
}
