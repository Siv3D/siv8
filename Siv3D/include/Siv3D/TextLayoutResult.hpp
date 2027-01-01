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

	/// @brief テキストの矩形内配置を計測した結果
	/// @see @ref drawable_text_area "矩形内での折り返しと省略"
	struct TextLayoutResult
	{
		/// @brief 全文を省略せずに配置できたか
		/// @remark 全文を表示しても、行の幅や縦書きの列の高さが枠を超えた場合は false です。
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
