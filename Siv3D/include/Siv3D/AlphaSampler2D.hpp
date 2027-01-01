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
# include <array>
# include "Array.hpp"
# include "ImageView.hpp"
# include "Optional.hpp"
# include "Random.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	AlphaSampler2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 画像のアルファ値に比例する確率で画素を抽選します。
	/// @remark 作成時に領域全体を走査します。同じ分布から何度も抽選する場合は、このオブジェクトを再利用してください。
	/// @remark 元画像を参照し続けません。画像の変更を反映するには reset() を呼びます。
	/// @remark 分布が空なら、どちらの sample() も乱数を消費しません。
	class AlphaSampler2D
	{
	public:

		/// @brief 空の分布を作成します。
		[[nodiscard]]
		AlphaSampler2D() = default;

		/// @brief 画像または部分領域から抽選用の分布を作成します。
		/// @param src アルファ値を読み取る領域。RGB の値は使いません。
		[[nodiscard]]
		explicit AlphaSampler2D(ImageView src);

		/// @brief 記憶領域を再利用してアルファ値の分布を作り直します。
		/// @param src アルファ値を読み取る領域。空または全透明なら空の分布になります。
		void reset(ImageView src);

		/// @brief 抽選できる画素がないとき true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 現在のスレッドの乱数エンジンで画素を 1 つ抽選します。
		/// @return 入力領域の左上を (0, 0) とする画素座標。分布が空の場合は none
		/// @remark 画素の中心を使うには、結果を Vec2 に変換して Vec2{ 0.5, 0.5 } を足します。
		[[nodiscard]]
		Optional<Point> sample() const;

		/// @brief 指定した乱数エンジンで画素を 1 つ抽選します。
		/// @param urbg 乱数エンジン
		/// @return sample() と同じ局所座標。分布が空の場合は none
		[[nodiscard]]
		Optional<Point> sample(Concept::UniformRandomBitGenerator auto&& urbg) const;

	private:

		struct Block
		{
			uint64 begin;
			uint32 offset;
			std::array<uint8, 20> weights;
		};

		Array<Block> m_blocks;
		uint64 m_totalWeight = 0;
		uint32 m_width = 0;

		[[nodiscard]]
		Point pointAt(uint64 weight) const noexcept;
	};
}

# include "detail/AlphaSampler2D.ipp"
