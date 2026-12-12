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
# include "LineCap.hpp"
# include "LinePattern.hpp"

namespace s3d
{
	/// @brief 線のスタイル
	struct LineStyle
	{
		struct Parameters
		{
			LinePattern type;

			LineCap cap;

			double dotOffset = 0.0;

			[[nodiscard]]
			constexpr Parameters operator ()(double _dotOffset) const noexcept;
		};

		LinePattern type = LinePattern::Solid;

		LineCap cap = LineCap::Square;

		double dotOffset = 0.0;

		[[nodiscard]]
		constexpr LineStyle() = default;

		[[nodiscard]]
		constexpr LineStyle(const Parameters& params) noexcept;

		static constexpr Parameters Square{ LinePattern::Solid, LineCap::Square, 0.0 };

		static constexpr Parameters Round{ LinePattern::Solid, LineCap::Round, 0.0 };

		static constexpr Parameters Flat{ LinePattern::Solid, LineCap::Flat, 0.0 };

		static constexpr Parameters Dotted{ LinePattern::Dotted, LineCap::Square, 0.0 };

		static constexpr Parameters Dashed{ LinePattern::Dashed, LineCap::Square, 0.0 };

		static constexpr Parameters LongDash{ LinePattern::LongDash, LineCap::Square, 0.0 };

		static constexpr Parameters DashDot{ LinePattern::DashDot, LineCap::Square, 0.0 };

		/// @brief 線幅を直径とする丸い点線です。
		/// @remark 直線と開いた折れ線・曲線では、位相 0 のときに両端に点の中心が来るよう間隔を調整します。
		/// 線幅より短い場合は中央に 1 点を置きます。長さ 0 の折れ線・曲線は描画されません。
		/// 位相を 2 増やすと 1 周期進みます。
		static constexpr Parameters RoundDot{ LinePattern::RoundDot, LineCap::Square, 0.0 };

		static constexpr Parameters DottedFlat{ LinePattern::Dotted, LineCap::Flat, 0.0 };

		static constexpr Parameters DashedFlat{ LinePattern::Dashed, LineCap::Flat, 0.0 };

		static constexpr Parameters LongDashFlat{ LinePattern::LongDash, LineCap::Flat, 0.0 };

		static constexpr Parameters DashDotFlat{ LinePattern::DashDot, LineCap::Flat, 0.0 };

		/// @brief 直線と開いた折れ線・曲線で、点の中心間隔を線幅の 2 倍に保ち、両端で切り取る丸い点線です。
		static constexpr Parameters RoundDotFlat{ LinePattern::RoundDot, LineCap::Flat, 0.0 };

	};
}

# include "detail/LineStyle.ipp"
