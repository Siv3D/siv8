//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include "Spline2D.hpp"

namespace s3d
{
	/// @brief 直線、二次・三次ベジェ曲線を順につないで Spline2D を作ります。
	/// @remark 各区間は、直前の終点（最初は指定した始点）から始まります。接線は自動調整しません。
	/// @pre 座標には有限の値を使い、計算途中の値も double の範囲に収めてください。
	/// @code
	/// const auto leaf = Spline2DBuilder{ { 0, 0 } }
	///     .quadTo({ -40, -50 }, { 10, -100 })
	///     .cubicTo({ 16, -70 }, { 44, -35 }, { 0, 0 })
	///     .build(CloseRing::Yes);
	/// const Polygon mark = leaf.toPolygon();
	/// @endcode
	class Spline2DBuilder
	{
	public:

		/// @brief 始点を指定して経路の作成を始めます。
		[[nodiscard]]
		explicit Spline2DBuilder(Vec2 start) noexcept;

		/// @brief 閉じるための直線も含め、指定した区間数まで再確保なしで格納できるようにします。
		void reserve(size_t segmentCount);

		/// @brief end までの直線を追加します。
		/// @return *this
		Spline2DBuilder& lineTo(Vec2 end);

		/// @brief control を制御点とする end までの二次ベジェ曲線を追加します。
		/// @return *this
		Spline2DBuilder& quadTo(Vec2 control, Vec2 end);

		/// @brief control1, control2 を順に制御点とする end までの三次ベジェ曲線を追加します。
		/// @return *this
		Spline2DBuilder& cubicTo(Vec2 control1, Vec2 control2, Vec2 end);

		/// @brief 区間を取り出して経路を作成します。次の区間は元の始点から始まります。
		/// @param closeRing Yes で閉じた経路にします。終点が始点と一致しない場合だけ、始点までの直線を追加します。
		/// @return 作成した経路。区間がなければ空です。No では始点と終点が一致していても開いた経路です。
		[[nodiscard]]
		Spline2D build(CloseRing closeRing = CloseRing::No);

	private:

		Vec2 m_start;
		Array<Bezier3> m_segments;

		[[nodiscard]]
		Vec2 current() const noexcept;
	};
}

# include "detail/Spline2DBuilder.ipp"
