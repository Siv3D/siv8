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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PointsPerCircle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 円周 1 周を何分割して近似するかを指定します。
	/// @remark 例えば `Circle{ 100 }.asPolygon(PointsPerCircle{ 6 })` は正六角形を作成します。
	/// 半径に応じて分割数を変える場合は QualityFactor を使えます。
	/// @anchor points_per_circle_polygon_limit
	/// @remark `asPolygon()`、`pieAsPolygon()`、`arcAsPolygon()` は、生成する頂点数が 65,535 を超えると空の Polygon を返します。
	/// 頂点数には中心や端点、内周も含みます。例えば全周のドーナツ形では分割数の 2 倍になります。
	class PointsPerCircle
	{
	public:

		/// @brief 最小の分割数
		static constexpr uint32 MinPoints = 3u;

		/// @brief 既定の分割数
		static constexpr uint32 DefaultPoints = 24u;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 分割数を 24 に設定します。
		[[nodiscard]]
		PointsPerCircle() = default;

		/// @brief 円周 1 周の分割数を設定します。
		/// @param value 分割数。3 未満の場合は 3 になります。
		/// @remark 分割数に上限の補正は行いません。
		[[nodiscard]]
		explicit constexpr PointsPerCircle(uint32 value) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	value
		//
		////////////////////////////////////////////////////////////////

		/// @brief 分割数を返します。
		/// @return 設定された分割数（3 以上）
		[[nodiscard]]
		constexpr uint32 value() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Default
		//
		////////////////////////////////////////////////////////////////

		/// @brief 既定の分割数を使う設定を返します。
		/// @return `PointsPerCircle{ DefaultPoints }`
		static constexpr PointsPerCircle Default() noexcept;

	private:

		uint32 m_value = 24;
	};
}

# include "detail/PointsPerCircle.ipp"
