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
	/// @brief 線のパターン、線端、破線の位相を指定します。
	/// @remark `LineStyle::Dashed` などのプリセットをそのまま描画関数に渡せます。
	/// `LineStyle::Dashed(phase)` のように位相を増やすと、模様が始点から終点の方向へ移動します。
	/// @anchor line_style_phase
	/// @par 位相の単位
	/// 線幅を 1 とし、`Dotted` と `RoundDot` は 2、`Dashed` は 4、`LongDash` と `DashDot` は 10 で 1 周期です。
	/// `Flat` 付きのプリセットも同じ周期です。実線では位相を使いません。
	/// 開いた線の `RoundDot` や、全周に合わせて周期を調整する円弧や枠では、位相の移動量も間隔に合わせて変わります。
	/// @par 上下の破線を逆向きに毎秒 1 周期ずつ動かす例
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	while (System::Update())
	/// 	{
	/// 		const double phase = (Scene::Time() * 4);
	/// 		Line{ 96, 260, 704, 260 }.draw(LineStyle::Dashed(phase), 12, Palette::Skyblue);
	/// 		Line{ 96, 340, 704, 340 }.draw(LineStyle::Dashed(-phase), 12, Palette::Orange);
	/// 	}
	/// }
	/// @endcode
	struct LineStyle
	{
		/// @brief 位相を指定できる線のプリセットです。
		struct Parameters
		{
			/// @brief 線のパターン
			LinePattern type;

			/// @brief 線端のスタイル
			LineCap cap;

			/// @brief 破線の位相
			double dotOffset = 0.0;

			/// @brief 位相だけを指定した値に置き換えたコピーを返します。
			/// @param _dotOffset 新しい位相。負の値も指定できます。
			/// @return パターンと線端を引き継いだ設定
			/// @see @ref line_style_phase "位相の単位"
			[[nodiscard]]
			constexpr Parameters operator ()(double _dotOffset) const noexcept;
		};

		/// @brief 線のパターン
		LinePattern type = LinePattern::Solid;

		/// @brief 線全体の両端に適用するスタイルです。閉じた線では無視されます。
		LineCap cap = LineCap::Square;

		/// @brief 破線の位相
		/// @see @ref line_style_phase "位相の単位"
		double dotOffset = 0.0;

		/// @brief 両端が角型の実線（`LineStyle::Square`）に設定します。
		[[nodiscard]]
		constexpr LineStyle() = default;

		/// @brief プリセットから線のスタイルを作成します。
		/// @param params 線のパターン、線端、位相の設定
		[[nodiscard]]
		constexpr LineStyle(const Parameters& params) noexcept;

		/// @brief 両端を線幅の半分ずつ延ばした角型の実線です。
		static constexpr Parameters Square{ LinePattern::Solid, LineCap::Square, 0.0 };

		/// @brief 両端に半円を付けた実線です。
		static constexpr Parameters Round{ LinePattern::Solid, LineCap::Round, 0.0 };

		/// @brief 両端を延ばさずに描く実線です。
		static constexpr Parameters Flat{ LinePattern::Solid, LineCap::Flat, 0.0 };

		/// @brief 線幅と同じ長さの線分と隙間を交互に並べる点線です。
		static constexpr Parameters Dotted{ LinePattern::Dotted, LineCap::Square, 0.0 };

		/// @brief 線幅の 2.4 倍の線分と 1.6 倍の隙間を繰り返す破線です。
		static constexpr Parameters Dashed{ LinePattern::Dashed, LineCap::Square, 0.0 };

		/// @brief 線幅の 7 倍の線分と 3 倍の隙間を繰り返す破線です。
		static constexpr Parameters LongDash{ LinePattern::LongDash, LineCap::Square, 0.0 };

		/// @brief 長い線分と四角い点を交互に並べる一点鎖線です。
		static constexpr Parameters DashDot{ LinePattern::DashDot, LineCap::Square, 0.0 };

		/// @brief 線幅を直径とする丸い点線です。
		/// @remark 直線と開いた折れ線・曲線では、位相 0 のときに両端に点の中心が来るよう間隔を調整します。
		/// 線幅より短い場合は中央に 1 点を置きます。長さ 0 の折れ線・曲線は描画されません。
		/// 位相を 2 増やすと 1 周期進みます。
		static constexpr Parameters RoundDot{ LinePattern::RoundDot, LineCap::Square, 0.0 };

		/// @brief 線全体の両端で切り取る `Dotted` です。
		static constexpr Parameters DottedFlat{ LinePattern::Dotted, LineCap::Flat, 0.0 };

		/// @brief 線全体の両端で切り取る `Dashed` です。
		static constexpr Parameters DashedFlat{ LinePattern::Dashed, LineCap::Flat, 0.0 };

		/// @brief 線全体の両端で切り取る `LongDash` です。
		static constexpr Parameters LongDashFlat{ LinePattern::LongDash, LineCap::Flat, 0.0 };

		/// @brief 線全体の両端で切り取る `DashDot` です。
		static constexpr Parameters DashDotFlat{ LinePattern::DashDot, LineCap::Flat, 0.0 };

		/// @brief 直線と開いた折れ線・曲線で、点の中心間隔を線幅の 2 倍に保ち、両端で切り取る丸い点線です。
		static constexpr Parameters RoundDotFlat{ LinePattern::RoundDot, LineCap::Flat, 0.0 };

	};
}

# include "detail/LineStyle.ipp"
