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
# include "Common.hpp"
# include "Utility.hpp"
# include "PointsPerCircle.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	CurveQuality
	//
	////////////////////////////////////////////////////////////////

	/// @brief 曲線を線分で近似するときの分割数を調整する係数
	/// @remark 例えば `Circle{ 100 }.asPolygon(CurveQuality{ 2.0 })` は既定の設定より細かく円を近似します。
	/// 円周の分割数を直接指定するには PointsPerCircle を使います。
	class CurveQuality
	{
	public:

		/// @brief 既定の品質係数
		static constexpr double DefaultQuality = 1.0;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 品質係数を 1.0 に設定します。
		[[nodiscard]]
		CurveQuality() = default;

		/// @brief 曲線の品質係数を設定します。
		/// @param value 品質係数。負の値は 0 になります。
		[[nodiscard]]
		explicit constexpr CurveQuality(double value) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator *
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		constexpr CurveQuality operator *(double s) const noexcept;

		[[nodiscard]]
		friend constexpr CurveQuality operator *(double s, const CurveQuality& q) noexcept
		{
			return CurveQuality{ q.m_value * s };
		}

		////////////////////////////////////////////////////////////////
		//
		//	value
		//
		////////////////////////////////////////////////////////////////

		/// @brief 品質係数を返します。
		[[nodiscard]]
		constexpr double value() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toPointsPerCircle
		//
		////////////////////////////////////////////////////////////////

		/// @brief 半径と品質係数から円周 1 周の分割数を求めます。
		/// @param r 円の半径。絶対値を使います。
		/// @return 8 以上 252 以下の 4 の倍数の分割数
		[[nodiscard]]
		constexpr PointsPerCircle toPointsPerCircle(double r) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Default
		//
		////////////////////////////////////////////////////////////////

		/// @brief 既定の品質係数を使う設定を返します。
		[[nodiscard]]
		static constexpr CurveQuality Default() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FromSceneScaling
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の描画変換の RMS 拡大率を使って品質係数を作成します。
		/// @param s RMS 拡大率に乗じる係数
		/// @return Graphics2D::GetRMSScaling() に `s` を乗じた品質係数。積が負の場合は 0
		[[nodiscard]]
		static CurveQuality FromSceneScaling(double s = 1.0) noexcept;

	private:

		double m_value = DefaultQuality;
	};
}

# include "detail/CurveQuality.ipp"
