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
# include <memory>
# include <span>
# include "Brush2D.hpp"
# include "ColorGradient.hpp"
# include "PointsAndVectors.hpp"

namespace s3d
{
	/// @brief 複数の位置と色を一度準備し、線形・放射グラデーションで共有するための配色です。
	/// @remark 隣り合う色はアルファを乗算してから補間します。指定区間の外では最寄りの端の色を使い、1 色なら全体がその色になります。
	/// @remark 同じ配色で軸や中心を変えるときはこのオブジェクトを再利用すると、配色の準備と転送を減らせます。
	/// @remark 2 色だけで両端を指定する場合は Pattern::LinearGradient や Pattern::RadialGradient も使えます。
	/// @code
	/// const GradientRamp ink{
	///     { 0.0, ColorF{ U"#6350DF" } },
	///     { 0.6, ColorF{ U"#26E1C1" } },
	///     { 1.0, ColorF{ U"#FFD253" } },
	/// };
	/// RectF{ 40, 40, 240, 120 }.draw(ink.linear({ 40, 40 }, { 280, 160 }));
	/// Circle{ 400, 100, 80 }.draw(ink.radial({ 372, 76 }, 110));
	/// @endcode
	class GradientRamp
	{
	public:

		/// @brief 一つの配色に指定できる位置の最大数
		static constexpr size_t MaxStops = 128;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 位置の昇順に並べた色をコピーします。
		/// @param stops 0～1 の位置とアルファを乗算していない色の組
		/// @throws Error 個数が 1～MaxStops の範囲外、位置が範囲外、または float に変換した位置が厳密な昇順でない場合
		[[nodiscard]]
		GradientRamp(std::initializer_list<ColorGradient::Stop> stops);

		/// @brief 配列から配色をコピーします。位置と個数の条件はリストからの作成と同じです。
		/// @param stops 位置の昇順に並べた位置と色の組
		/// @throws Error 位置または個数が条件を満たさない場合
		[[nodiscard]]
		explicit GradientRamp(std::span<const ColorGradient::Stop> stops);

		GradientRamp(const GradientRamp&) noexcept = default;

		GradientRamp& operator =(const GradientRamp&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	linear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 始点から終点に向かって色が変化する塗りを作成します。
		/// @param start 位置 0 に対応する始点
		/// @param end 位置 1 に対応する終点
		/// @return 線形グラデーション。始点と終点が同じときは全体が最後の色になります。
		[[nodiscard]]
		Brush2D linear(Vec2 start, Vec2 end) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	radial
		//
		////////////////////////////////////////////////////////////////

		/// @brief 中心から外側へ色が変化する塗りを作成します。
		/// @param center 位置 0 に対応する中心
		/// @param radius 位置 1 に対応する半径（0 以上）
		/// @return 放射グラデーション。半径が 0 のときは全体が最後の色になります。
		[[nodiscard]]
		Brush2D radial(Vec2 center, double radius) const noexcept;

	private:

		std::shared_ptr<const Array<Float4>> m_data;
	};
}
