//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include "Spline2D.hpp"
# include "DistanceMode.hpp"
# include "detail/Bezier3ArcLengthTable.hpp"

namespace s3d
{
	/// @brief 経路上の座標と進行方向
	struct SplineSample2D
	{
		/// @brief 曲線上の座標
		Vec2 point{ 0, 0 };

		/// @brief 区間のパラメータが増える方向の単位接線。微分がゼロのときはゼロベクトル。
		Vec2 tangent{ 0, 0 };
	};

	/// @brief 経路への射影結果。最近点とその接線、始点からの道のりを表します。
	struct SplineProjection2D
	{
		/// @brief 最近点の区間番号とパラメータ
		SplineLocation location;

		/// @brief 経路上の最近点
		Vec2 point{ 0, 0 };

		/// @brief 指定した点から point までの距離の二乗
		double distanceSq = 0.0;

		/// @brief 選ばれた区間の進行方向を表す単位接線。微分がゼロのときはゼロベクトル。
		Vec2 tangent{ 0, 0 };

		/// @brief 経路の始点から location まで、曲線に沿って測った距離
		double distanceAlong = 0.0;
	};

	/// @brief Spline2D 上の位置と、始点からの距離を相互に求めるためのクラスです。
	/// 例えば速度が毎秒 120 なら、距離に 120 * Scene::DeltaTime() を加えて pointAtDistance() を呼びます。
	/// @remark 曲線を所有するため、元の Spline2D を変更・破棄しても使い続けられます。形を変えた場合は作り直してください。
	/// @remark 作成時に長さを計算します。検索時には領域の確保や経路全体の長さの再計算を行いません。
	/// @remark 長さと距離からの位置は数値計算による近似です。描画用の折れ線の分割数には依存しません。
	class Spline2DMeasure
	{
	public:

		/// @brief 空の経路の計測結果を作成します。
		[[nodiscard]]
		Spline2DMeasure() = default;

		/// @brief 曲線を保存し、距離検索の準備をします。
		/// @param spline 計測する曲線。元の曲線が不要なら、非 const の変数から `std::move(spline)` で渡すとコピーを省けます。
		[[nodiscard]]
		explicit Spline2DMeasure(Spline2D spline);

		/// @brief 曲線と計測結果をコピーします。
		Spline2DMeasure(const Spline2DMeasure&) = default;

		/// @brief 曲線と計測結果を移動します。
		Spline2DMeasure(Spline2DMeasure&&) noexcept = default;

		/// @brief 曲線と計測結果を置き換えます。
		/// @return *this
		Spline2DMeasure& operator =(Spline2DMeasure other) noexcept;

		/// @brief 計測した経路が空の場合に true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief 経路全体の長さを返します。
		/// @return 座標と同じ単位の長さ。空の経路なら 0。
		[[nodiscard]]
		double length() const noexcept;

		/// @brief 計測に使った曲線を参照します。
		/// @return 所有する曲線。このオブジェクトの破棄・代入・swap() まで有効です。
		[[nodiscard]]
		const Spline2D& spline() const& noexcept;
		const Spline2D& spline() const&& = delete;

		/// @brief 始点から指定した距離にある区間とパラメータを求めます。
		/// @param distanceFromStart 始点から曲線に沿って測った距離。有限の値。
		/// @param mode 始点より前、または終点より先の距離の扱い
		/// @return 曲線上の位置。長さが 0 の経路では { 0, 0 }。
		/// @throws std::out_of_range 経路が空の場合
		/// @remark 内部の接続点では後ろの区間の t = 0 を選び、長さ 0 の区間を飛ばします。
		/// @remark Clamp の始点は最初の区間の t = 0、終点は最後の区間の t = 1 です。
		[[nodiscard]]
		SplineLocation locationAtDistance(double distanceFromStart, DistanceMode mode = DistanceMode::Clamp) const;

		/// @brief 始点から指定した距離にある座標を求めます。
		/// @param distanceFromStart 始点から曲線に沿って測った距離。有限の値。
		/// @param mode 始点より前、または終点より先の距離の扱い
		/// @return 曲線上の座標。長さが 0 の経路では始点。
		/// @throws std::out_of_range 経路が空の場合
		[[nodiscard]]
		Vec2 pointAtDistance(double distanceFromStart, DistanceMode mode = DistanceMode::Clamp) const;

		/// @brief 始点から指定した距離で、座標と進行方向をまとめて求めます。
		/// @param distanceFromStart 始点から曲線に沿って測った距離。有限の値。
		/// @param mode 始点より前、または終点より先の距離の扱い
		/// @return locationAtDistance() が選ぶ区間上の座標と接線
		/// @throws std::out_of_range 経路が空の場合
		/// @remark 座標だけが必要な場合は pointAtDistance() で接線の計算を省けます。
		[[nodiscard]]
		SplineSample2D sampleAtDistance(double distanceFromStart, DistanceMode mode = DistanceMode::Clamp) const;

		/// @brief 区間とパラメータで指定した位置までの距離を求めます。
		/// @param location 有効な区間番号と、0～1 の有限のパラメータ
		/// @return 始点からその位置まで、曲線に沿って測った距離
		/// @throws std::out_of_range 区間番号が経路の区間数以上の場合
		/// @remark 閉じた経路の最後の区間の t = 1 は、0 ではなく全長を返します。
		[[nodiscard]]
		double distanceAt(SplineLocation location) const;

		/// @brief 点を経路に射影し、最近点の接線と始点からの道のりも求めます。
		/// @param point 経路と同じ座標系で表した有限の座標
		/// @return Spline2D::computeClosestPoint() と同じ最近点に、接線と `distanceAt(location)` を加えた結果。空の経路なら none。
		/// @remark 例えば (0, 0) から (10, 0) への直線に (3, 2) を射影すると、`point` は (3, 0)、`distanceSq` は 4、`distanceAlong` は 3 です。
		/// @remark 折れ目では最近点に選ばれた区間の接線を返すため、同じ道のりで sampleAtDistance() が返す向きと異なることがあります。
		/// @remark 検索は全区間を対象にします。最近点だけが必要なら `spline().computeClosestPoint(point)` で接線と道のりの計算を省けます。
		[[nodiscard]]
		Optional<SplineProjection2D> project(Vec2 point) const;

		/// @brief 別の計測結果と、所有する曲線を含めて交換します。
		void swap(Spline2DMeasure& other) noexcept;

	private:

		Spline2D m_spline;
		Array<detail::Bezier3ArcLengthTable> m_tables;
		Array<double> m_prefixLengths;
	};
}

# include "detail/Spline2DMeasure.ipp"
