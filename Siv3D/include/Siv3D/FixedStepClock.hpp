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
# include "Hertz.hpp"
# include "Scene.hpp"

namespace s3d
{
	namespace detail
	{
		inline constexpr int32 DefaultMaxStepsPerFrame = 8;
	}

	/// @brief 1 フレーム分の固定更新の回数と描画用の補間情報
	/// @remark 範囲 for では `0` から `count - 1` までの更新番号を順に返します。`count` が 0 のときは空です。
	/// @remark `const auto frame = clock.advance();` として、`for (auto i : frame)` の後も `frame.alpha` を使えます。
	struct FixedStepFrame
	{
		/// @brief 今回の更新回数（0 以上）
		int32 count = 0;

		/// @brief 前回と今回の固定更新の結果を補間して描画する際の係数 [0, 1)
		double alpha = 0.0;

		/// @brief 今回、更新回数の上限を超えたために破棄した時間（秒）
		double droppedTime = 0.0;

		/// @brief 更新番号の範囲の先頭を指すイテレータを返します。
		[[nodiscard]]
		constexpr auto begin() const noexcept;

		/// @brief 更新番号の範囲の終端を指すイテレータを返します。
		[[nodiscard]]
		constexpr auto end() const noexcept;
	};

	/// @brief 経過時間から一定の刻み幅で進める更新の回数を求める時計
	/// @remark `FixedStepClock clock{ 120_Hz };` をループの外で作成し、描画フレームごとに 1 回だけ `advance()` を呼びます。
	/// `for (auto i : clock.advance()) { update(i); }` で、1 フレームに 0 回以上の更新を行えます。
	/// 物理ワールドと同じ周波数で進めるには `auto clock = world.makeClock();` を使います。
	/// `count` が 0 ならキーの押下などの単発入力を持ち越し、1 以上なら最初の更新で一度だけ使います。押し続けている間の力は毎回加えます。
	class FixedStepClock
	{
	public:

		/// @brief 固定更新の周波数と 1 フレームの更新回数の上限を設定して時計を作成します。
		/// @param frequency 固定更新の周波数（1 ～ 1,000,000,000 Hz の整数。既定は 120 Hz）
		/// @param maxSteps 1 回の `advance()` で返す更新回数の上限。1 以上。既定は 8 回
		/// @throws Error 周波数が整数でない場合、または引数が範囲外の場合
		[[nodiscard]]
		explicit FixedStepClock(Hertz frequency = 120_Hz, int32 maxSteps = detail::DefaultMaxStepsPerFrame);

		/// @brief 時計を進め、1 回の更新に満たない端数を次回に持ち越します。
		/// @param elapsed 前回からの経過時間（秒、0 以上の有限値）。省略時は Scene::DeltaTime() を使います。
		/// @return 更新番号を列挙できる FixedStepFrame。更新回数、補間係数、上限を超えて破棄した時間を含みます。
		/// @remark 例えば既定の設定で最初に 0.1 秒進めると、`count` は 8 になり、4 回分の時間を破棄します。
		/// `clock.advance(Scene::DeltaTime() * 0.5)` で固定更新の刻み幅を保ったまま時間の進みを半分にできます。
		/// @throws Error 経過時間が負の場合。時計は進みません。
		[[nodiscard]]
		FixedStepFrame advance(double elapsed = Scene::DeltaTime());

		/// @brief 周波数と更新回数の上限を保ったまま、持ち越した時間を消去します。
		void reset() noexcept;

	private:

		int32 m_frequency;

		int32 m_maxSteps;

		int64 m_phase = 0;

		double m_fractionalNanoseconds = 0.0;
	};
}

# include "detail/FixedStepClock.ipp"
