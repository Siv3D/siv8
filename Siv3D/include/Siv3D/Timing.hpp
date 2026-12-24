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
# include "Concepts.hpp"
# include "Duration.hpp"

namespace s3d
{
	/// @brief 経過時間から進捗やフェードの強さを求める関数
	/// @remark 有限値を指定してください。数値だけで指定する場合は、秒やフレーム数などの単位を揃えます。
	/// 長さに Duration を使う場合、経過時間には Duration または浮動小数点数の秒を指定できます。
	namespace Timing
	{
		////////////////////////////////////////////////////////////////
		//
		//	Progress
		//
		////////////////////////////////////////////////////////////////

		/// @brief 経過時間に比例して 0 から 1 に増える進捗を返します。
		/// @param elapsed 開始からの経過時間
		/// @param duration 全体の長さ（0 以上）
		/// @return 開始前は 0、終了以降は 1。全長が 0 の場合は開始時に 1 になります。
		/// @remark 例えば 60 フレームで移動する場合は `EaseOutCubic(Timing::Progress(frame, 60))` で終盤に減速します。
		[[nodiscard]]
		constexpr double Progress(double elapsed, double duration) noexcept;

		/// @brief 経過時間と全長から 0～1 の進捗を返します。
		/// @param elapsed 開始からの経過時間
		/// @param duration 全体の長さ（0 以上）
		/// @remark `Timing::Progress(watch.elapsed() - 100ms, 500ms)` は 100 ms 待ってから 500 ms で 1 に達します。
		/// @see Progress(double, double)
		[[nodiscard]]
		constexpr double Progress(Duration elapsed, Duration duration) noexcept;

		/// @brief 経過秒数と全長から 0～1 の進捗を返します。
		/// @param elapsedSec 開始からの経過時間（秒）
		/// @param duration 全体の長さ（0 以上）
		/// @see Progress(double, double)
		[[nodiscard]]
		constexpr double Progress(Concept::FloatingPoint auto elapsedSec, Duration duration) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	FadeInOut
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した区間の両端で線形にフェードイン・フェードアウトする強さを返します。
		/// @param elapsed 開始からの経過時間
		/// @param duration フェードを含む全体の長さ（0 以上）
		/// @param fadeIn 開始から 0 → 1 に変化する長さ（0 以上）
		/// @param fadeOut 終了に向けて 1 → 0 に変化する長さ（0 以上）
		/// @return 0～1 の強さ。開始前と終了以降は 0。全長が 0 の場合は常に 0 です。
		/// @remark 長さ 0 のフェードは瞬時に切り替わります。両端のフェードが重なるときは小さい方の強さを使うため、
		/// 例えば `Timing::FadeInOut(4, 8, 6, 6)` では最大値の 2/3 になります。
		[[nodiscard]]
		constexpr double FadeInOut(double elapsed, double duration, double fadeIn, double fadeOut) noexcept;

		/// @brief 経過時間と各区間の長さからフェードの強さを返します。
		/// @param elapsed 開始からの経過時間
		/// @param duration フェードを含む全体の長さ（0 以上）
		/// @param fadeIn フェードインの長さ（0 以上）
		/// @param fadeOut フェードアウトの長さ（0 以上）
		/// @see FadeInOut(double, double, double, double)
		[[nodiscard]]
		constexpr double FadeInOut(Duration elapsed, Duration duration, Duration fadeIn, Duration fadeOut) noexcept;

		/// @brief 経過秒数と各区間の長さからフェードの強さを返します。
		/// @param elapsedSec 開始からの経過時間（秒）
		/// @param duration フェードを含む全体の長さ（0 以上）
		/// @param fadeIn フェードインの長さ（0 以上）
		/// @param fadeOut フェードアウトの長さ（0 以上）
		/// @remark `EffectGroup` の経過秒数 t に対し、`Timing::FadeInOut(t, 1500ms, 100ms, 200ms)` は 1.2 秒間 1 を保ちます。
		/// @see FadeInOut(double, double, double, double)
		[[nodiscard]]
		constexpr double FadeInOut(Concept::FloatingPoint auto elapsedSec, Duration duration, Duration fadeIn, Duration fadeOut) noexcept;
	}
}

# include "detail/Timing.ipp"
