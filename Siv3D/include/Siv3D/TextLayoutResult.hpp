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
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TextLayoutResult
	//
	////////////////////////////////////////////////////////////////

	/// @brief `DrawableText` で矩形にテキストを配置した結果
	/// @see @ref drawable_text_area "矩形内での折り返しと省略"
	struct TextLayoutResult
	{
		/// @brief 全文を省略せずに配置できたか
		/// @remark 高さが 1 行分に満たない矩形でも、1 行に収まる場合は `true` になります。
		bool fits = false;

		/// @brief 折り返しや末尾の省略を反映した配置領域。省略した場合は省略記号も含みます。
		RectF region{};

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全文を省略せずに配置できたかを返します。
		/// @return `fits` の値
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;
	};
}

# include "detail/TextLayoutResult.ipp"
