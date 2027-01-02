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

namespace s3d
{
	struct Color;
	struct ColorF;
	struct FormatData;

	/// @brief 知覚的な明度と 2 つの色の軸で表す色です。配色の補間や色の差の比較に使えます。
	/// @remark 各成分は有限値を指定します。sRGB の色域外の値も保持できます。
	/// @remark 同じ 2 色を繰り返し補間するときは、先に両端を OKLab に変換しておくと毎回の変換を省けます。
	/// @code
	/// const OKLab start = Palette::Red.toOKLab();
	/// const OKLab end = Palette::Lime.toOKLab();
	/// const ColorF middle = start.lerp(end, 0.5).toColorF(); // #D0A800
	/// @endcode
	struct OKLab
	{
		/// @brief 明度（通常 0～1）
		double l = 0.0;

		/// @brief 緑（負）から赤（正）への色の軸
		double a = 0.0;

		/// @brief 青（負）から黄（正）への色の軸
		double b = 0.0;

		/// @brief アルファ（通常 0～1）
		double alpha = 1.0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 不透明な黒を作成します。
		[[nodiscard]]
		constexpr OKLab() noexcept = default;

		/// @brief OKLab の各成分とアルファから色を作成します。
		/// @param _l 明度
		/// @param _a 緑から赤への色の成分
		/// @param _b 青から黄への色の成分
		/// @param _alpha アルファ
		[[nodiscard]]
		constexpr OKLab(double _l, double _a, double _b, double _alpha = 1.0) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief アルファを含む 4 成分を厳密に比較します。
		[[nodiscard]]
		friend constexpr bool operator ==(const OKLab&, const OKLab&) noexcept = default;

		////////////////////////////////////////////////////////////////
		//
		//	withAlpha
		//
		////////////////////////////////////////////////////////////////

		/// @brief アルファを変更した色を返します。
		/// @param _alpha 新しいアルファ
		[[nodiscard]]
		constexpr OKLab withAlpha(double _alpha) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	lerp
		//
		////////////////////////////////////////////////////////////////

		/// @brief OKLab の 3 成分とアルファをそれぞれ線形補間します。
		/// @param other 終点の色
		/// @param f 補間係数。0 で現在の色、1 で終点の色、範囲外では外挿します。
		/// @return 色域を制限していない補間結果
		/// @remark 透明な色の成分も補間します。色を保ったまま消すには終点に `withAlpha(0)` を使います。
		[[nodiscard]]
		constexpr OKLab lerp(const OKLab& other, double f) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	distanceFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief アルファを除く OKLab の 3 成分で色の差を求めます。
		/// @param other 比較する色
		/// @return OKLab 空間でのユークリッド距離
		[[nodiscard]]
		double distanceFrom(const OKLab& other) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toColorF, toColor
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画に使える sRGB の色に変換します。
		/// @return アルファを乗算していない、各成分が 0～1 の色
		/// @remark 線形 RGB の各成分を 0～1 に制限してから sRGB に変換します。色域外では明度や色相が変わることがあります。
		/// @remark アルファも 0～1 に制限します。透明でも RGB は保持します。
		[[nodiscard]]
		ColorF toColorF() const noexcept;

		/// @brief sRGB の色に変換し、各成分を 8 ビットに丸めます。
		/// @return `toColorF().toColor()` と同じ色
		[[nodiscard]]
		Color toColor() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toLinearSRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief アルファを乗算していない線形 sRGB に変換します。
		/// @return アルファを維持し、各成分を 0～1 に制限していない色
		/// @remark 色域外の値を含めて計算するときに使います。通常の描画には `toColorF()` を使います。
		[[nodiscard]]
		ColorF toLinearSRGB() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromLinearSRGB
		//
		////////////////////////////////////////////////////////////////

		/// @brief 線形 sRGB の色を OKLab に変換します。
		/// @param color アルファを乗算していない線形 sRGB の色
		/// @return アルファを維持した OKLab の色
		/// @remark `Linear::Palette` の色に使えます。通常の sRGB の色には `.toOKLab()` を使います。
		[[nodiscard]]
		static OKLab FromLinearSRGB(const ColorF& color) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromLCH
		//
		////////////////////////////////////////////////////////////////

		/// @brief OKLCH の明度・クロマ・色相から OKLab の色を作成します。
		/// @param l 明度（通常 0～1）
		/// @param c クロマ（0 以上）。0 で無彩色になります。
		/// @param h 色相（度、360° 周期）。0° は a 軸の正方向です。
		/// @param alpha アルファ
		/// @return 色域を制限していない OKLab の色
		/// @remark 例えば `OKLab::FromLCH(0.72, 0.12, i * 12.0)` で明度とクロマをそろえた配色を作れます。
		[[nodiscard]]
		static OKLab FromLCH(double l, double c, double h, double alpha = 1.0) noexcept;

		friend void Formatter(FormatData& formatData, const OKLab& value);
	};
}

# include "detail/OKLab.ipp"
