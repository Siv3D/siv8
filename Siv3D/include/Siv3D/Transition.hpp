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
# include "Duration.hpp"
# include "Easing.hpp"
# include "Scene.hpp"

namespace s3d
{
	/// @brief 入力に応じて 0 と 1 の間を往復する進捗
	/// @remark 例えば `Transition door{ 400ms, 200ms };` を 200 ms 開くと進捗は 0.5 です。そこから閉じると 100 ms で 0 に戻ります。
	/// 途中で反転しても同じイージングを使い続けると、表示値は同じ曲線を引き返します。
	class Transition
	{
	public:

		/// @brief 増加・減少それぞれの所要時間と初期値を指定します。
		/// @param inDuration 0 から 1 までの所要時間
		/// @param outDuration 1 から 0 までの所要時間
		/// @param initialValue 初期値。0～1 に制限します。
		[[nodiscard]]
		explicit constexpr Transition(const Duration& inDuration = SecondsF{ 0.2 }, const Duration& outDuration = SecondsF{ 0.1 }, double initialValue = 0.0) noexcept;

		/// @brief 現在の進捗から指定した方向に進めます。
		/// @param in 1 に向かう場合は true、0 に向かう場合は false
		/// @param deltaSec 前回からの経過時間（秒）。0 以下なら進捗を保ちます。
		/// @remark その方向の所要時間が 0 以下なら、経過時間が 0 でも直ちに端に到達します。
		/// 分割して更新したときの丸め誤差を考慮し、到着直前のごく小さな残りは端に揃えます。
		constexpr void update(bool in, double deltaSec = Scene::DeltaTime());

		/// @brief 経過時間を単位付きで指定して進めます。
		/// @param in 1 に向かう場合は true、0 に向かう場合は false
		/// @param deltaTime 前回からの経過時間
		/// @see update(bool, double)
		constexpr void update(bool in, Duration deltaTime);

		/// @brief イージングを適用する前の進捗（0～1）を返します。
		[[nodiscard]]
		constexpr double value() const noexcept;

		/// @brief トランジションの値が 0.0 であるかを返します。
		/// @return トランジションの値が 0.0 である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isZero() const noexcept;

		/// @brief トランジションの値が 1.0 であるかを返します。
		/// @return トランジションの値が 1.0 である場合 true, それ以外の場合は false
		[[nodiscard]]
		constexpr bool isOne() const noexcept;

		/// @brief 現在の進捗にイーズインを適用した値を返します。
		/// @param easingFunction 基本のイージング関数
		[[nodiscard]]
		constexpr double easeIn(double easingFunction(double) = Easing::Quart) const;

		/// @brief 現在の進捗にイーズアウトを適用した値を返します。
		/// @param easingFunction 基本のイージング関数。例えば `easeOut(Easing::Quad)` は進捗 0.5 で 0.75 を返します。
		[[nodiscard]]
		constexpr double easeOut(double easingFunction(double) = Easing::Quart) const;

		/// @brief 現在の進捗にイーズインアウトを適用した値を返します。
		/// @param easingFunction 基本のイージング関数
		[[nodiscard]]
		constexpr double easeInOut(double easingFunction(double) = Easing::Quart) const;

		/// @brief トランジションの値をリセットします。
		/// @param initialValue 新しい進捗。0～1 に制限します。
		constexpr void reset(double initialValue = 0.0) noexcept;

	private:

		double m_inDuration = 0.0;

		double m_outDuration = 0.0;

		double m_value = 0.0;
	};
}

# include "detail/Transition.ipp"
