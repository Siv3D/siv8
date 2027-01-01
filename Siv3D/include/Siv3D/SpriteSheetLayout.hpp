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
# include "Image.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	/// @brief 等しい大きさのコマを格子状に配置するスプライトシートのレイアウト
	/// @remark `SpriteSheetLayout layout{ { 64, 48 }, 8, 2, 1 };` なら、各コマの四辺に 1 ピクセルずつの余白を設けます。
	/// 余白の画素は呼び出し側で用意します。透明な素材には `Image atlas{ layout.size(), Color{ 0, 0 } };` が使えます。
	/// @remark シート全体のミップマップを使うと、縮小時に余白を越えて隣のコマの色が混ざる場合があります。
	struct SpriteSheetLayout
	{
		/// @brief 余白を除く各コマの寸法（ピクセル）
		Size cellSize{ 0, 0 };

		/// @brief 列数
		int32 columns = 1;

		/// @brief 行数
		int32 rows = 1;

		/// @brief 各コマの四辺に付ける余白の幅（ピクセル）。隣り合うコマの間隔はこの 2 倍です。
		int32 padding = 0;

		/// @brief 余白を含むシート全体の寸法を返します。
		/// @return コマの幅・高さ・列数・行数が正でない、余白が負、または寸法が Image の上限を超える場合は { 0, 0 }
		[[nodiscard]]
		constexpr Size size() const noexcept;

		/// @brief `atlas(layout.region(i))` への書き込みと `texture(layout.region(i))` の描画に使える、余白を除いた矩形を返します。
		/// @param index 左上を 0 とし、各行を左から右へ順に数えるコマ番号
		/// @return シート内の矩形。レイアウトが無効、または番号が範囲外の場合は { 0, 0, 0, 0 }
		[[nodiscard]]
		constexpr Rect region(int32 index) const noexcept;
	private:

		friend class SpriteSheet;

		[[nodiscard]]
		constexpr Rect regionUnchecked(int32 index) const noexcept;
	};
}

# include "detail/SpriteSheetLayout.ipp"
