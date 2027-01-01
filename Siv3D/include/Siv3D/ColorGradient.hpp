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
# include <initializer_list>
# include "Array.hpp"
# include "Colors.hpp"

namespace s3d
{
	/// @brief 任意の数の色と位置からなるグラデーション。画像や UI で同じ配色を使えます。
	class ColorGradient
	{
	public:

		/// @brief グラデーションの色と位置
		struct Stop
		{
			/// @brief 位置（0～1）
			double position;

			/// @brief アルファを乗算していない色（各成分 0～1）
			ColorF color;
		};

		/// @brief 位置の昇順に並べた色をコピーします。
		/// @throws Error 空、位置が範囲外、重複または逆順の場合
		[[nodiscard]]
		ColorGradient(std::initializer_list<Stop> stops);

		/// @brief 位置の昇順に並べた色の配列を受け取ります。
		/// @throws Error 空、位置が範囲外、重複または逆順の場合
		[[nodiscard]]
		explicit ColorGradient(Array<Stop> stops);

		/// @brief 隣り合う色の RGBA 各成分を線形補間します。両端の外では端の色を返します。
		/// @pre ムーブ元のオブジェクトには新しい配色を代入してから使用してください。
		/// @param position 位置。例として 0.5 はグラデーションの中央
		/// @return アルファを乗算していない色
		[[nodiscard]]
		ColorF operator ()(double position) const noexcept;

	private:

		Array<Stop> m_stops;
	};
}
