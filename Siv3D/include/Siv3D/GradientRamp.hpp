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
	/// @brief グラデーションの色を補間する色空間
	enum class ColorInterpolation : uint8
	{
		/// @brief 入力の RGB 値をそのまま使います。（既定）
		RGB,

		/// @brief sRGB の色を OKLab で補間し、sRGB に戻します。色域外の成分は 0～1 に制限します。
		OKLab,
	};

	/// @brief 複数の位置と色を一度準備し、線形・放射グラデーションで共有するための配色です。
	/// @remark 指定した色空間で各成分にアルファを乗算してから補間します。完全に透明な色の RGB は周囲に影響しません。
	/// @remark 指定区間の外では最寄りの端の色を使い、1 色なら全体がその色になります。
	/// @remark 同じ配色で軸や中心を変えるときはこのオブジェクトを再利用すると、配色の準備と転送を減らせます。
	/// @remark OKLab は明るさの変化を滑らかにしたい場合に適しています。RGB では描画時に画素ごとの sRGB への変換を省けます。
	/// @remark RGB で両端の 2 色だけを指定する場合は Pattern::LinearGradient や Pattern::RadialGradient も使えます。
	/// @code
	/// const ColorGradient::Stop stops[]{
	///     { 0.0, ColorF{ U"#6350DF" } },
	///     { 0.6, ColorF{ U"#26E1C1" } },
	///     { 1.0, ColorF{ U"#FFD253" } },
	/// };
	/// const GradientRamp ink{ stops, ColorInterpolation::OKLab };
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

		/// @brief 位置の昇順に並べた色をコピーし、RGB で補間する配色を作成します。
		/// @param stops 0～1 の位置とアルファを乗算していない色の組
		/// @throws Error 個数が 1～MaxStops の範囲外、位置が範囲外、または float に変換した位置が厳密な昇順でない場合
		[[nodiscard]]
		GradientRamp(std::initializer_list<ColorGradient::Stop> stops);

		/// @brief 補間する色空間を指定して配色を作成します。
		/// @param stops 位置の昇順に並べた位置とアルファを乗算していない色の組
		/// @param interpolation 補間する色空間。OKLab の場合は sRGB の色を指定します。
		/// @throws Error 位置または個数が条件を満たさない場合
		[[nodiscard]]
		GradientRamp(std::initializer_list<ColorGradient::Stop> stops, ColorInterpolation interpolation);

		/// @brief 配列から RGB で補間する配色を作成します。位置と個数の条件はリストからの作成と同じです。
		/// @param stops 位置の昇順に並べた位置と色の組
		/// @throws Error 位置または個数が条件を満たさない場合
		[[nodiscard]]
		explicit GradientRamp(std::span<const ColorGradient::Stop> stops);

		/// @brief 補間する色空間を指定して配列から配色を作成します。
		/// @param stops 位置の昇順に並べた位置とアルファを乗算していない色の組
		/// @param interpolation 補間する色空間。OKLab の場合は sRGB の色を指定します。
		/// @throws Error 位置または個数が条件を満たさない場合
		[[nodiscard]]
		GradientRamp(std::span<const ColorGradient::Stop> stops, ColorInterpolation interpolation);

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
		ColorInterpolation m_interpolation;
	};
}
