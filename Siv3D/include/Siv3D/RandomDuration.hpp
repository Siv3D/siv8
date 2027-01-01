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

/// @file RandomDuration.hpp
/// @brief ランダムな時間を `Duration` で返します。
/// @details 秒数を `double` として選びます。範囲の両端と幅は秒単位で `double` の有限値に収めてください。
/// 乱数エンジンを省略すると、現在のスレッドの既定の乱数エンジンを使います。

# pragma once
# include "Common.hpp"
# include "Random.hpp"
# include "Duration.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Random
	//
	////////////////////////////////////////////////////////////////

	/// @brief 0 秒を下限として時間を一様に選びます。
	/// @param max 時間の上限（0 秒以上の有限値）
	/// @return 0 秒以上 max 未満の時間。max が 0 秒の場合は 0 秒
	[[nodiscard]]
	Duration Random(const Duration& max) noexcept;

	/// @brief 0 秒を下限として時間を一様に選びます。
	/// @param max 時間の上限（0 秒以上の有限値）
	/// @param urbg 使用する乱数エンジン
	/// @return 0 秒以上 max 未満の時間。max が 0 秒の場合は 0 秒
	[[nodiscard]]
	Duration Random(const Duration& max, Concept::UniformRandomBitGenerator auto&& urbg) noexcept;

	/// @brief 指定した範囲から時間を一様に選びます。
	/// @param min 時間の下限
	/// @param max 時間の上限（min 以上）
	/// @return min 以上 max 未満の時間。両端が等しい場合はその値
	/// @par 使用例
	/// ミリ秒と秒を組み合わせて待ち時間を指定できます。
	/// @code
	/// const Duration delay = Random(250ms, 1s); // 0.25 秒以上 1 秒未満
	/// @endcode
	[[nodiscard]]
	Duration Random(const Duration& min, const Duration& max) noexcept;

	/// @brief 指定した範囲から時間を一様に選びます。
	/// @param min 時間の下限
	/// @param max 時間の上限（min 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return min 以上 max 未満の時間。両端が等しい場合はその値
	[[nodiscard]]
	Duration Random(const Duration& min, const Duration& max, Concept::UniformRandomBitGenerator auto&& urbg) noexcept;
}

# include "detail/RandomDuration.ipp"
