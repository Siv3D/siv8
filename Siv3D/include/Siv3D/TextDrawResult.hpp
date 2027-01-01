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
# include "TextBoundary.hpp"

namespace s3d
{
	/// @brief 文字列やリッチテキストの矩形内での描画結果
	struct TextDrawResult
	{
		/// @brief 描画の成否と原文の収まり
		enum class Status : uint8
		{
			/// @brief 配置または描画に失敗しました。
			Failed,

			/// @brief 全文が枠に収まりました。
			Fits,

			/// @brief 本文の一部または全部を省略しました。省略記号がない場合も含みます。
			Truncated,

			/// @brief 全文を表示し、行の幅または縦書きの列の高さが枠を超えました。
			Overflow,
		};

		/// @brief 描画結果
		Status status = Status::Failed;

		/// @brief 描画位置を反映した配置領域。字形のはみ出しは含みません。失敗時は空の矩形です。
		RectF region{};

		/// @brief 省略した原文の範囲。全文表示時は原文末尾の空範囲、失敗時は空範囲 [0, 0) です。
		TextRange omittedRange{};

		/// @brief 描画処理に成功したかを返します。枠に 1 行または 1 列も入らなかった場合も成功です。
		[[nodiscard]]
		constexpr bool succeeded() const noexcept;

		/// @brief 全文が枠に収まったかを返します。
		[[nodiscard]]
		constexpr bool fits() const noexcept;

		/// @brief 本文を省略したかを返します。
		[[nodiscard]]
		constexpr bool isTruncated() const noexcept;
	};
}

# include "detail/TextDrawResult.ipp"
