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
# include <ranges>
# include "Concepts.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	step
	//
	////////////////////////////////////////////////////////////////

	/// @brief 0 から始まる整数を昇順に列挙します。
	/// @tparam IndexType インデックスの整数型（既定は int32）
	/// @param n 終点（含まない）
	/// @return 0 以上 `n` 未満の整数を昇順にたどる範囲
	/// @remark `n` は 0 以上である必要があります。
	template <Concept::Integral IndexType = int32>
	[[nodiscard]]
	constexpr auto step(IndexType n) noexcept;

	/// @brief 初項と公差を指定して等差数列を作成します。
	/// @tparam IndexType インデックスの整数型（既定は int32）
	/// @param start 範囲の開始値
	/// @param n 要素数（0 以上）
	/// @param step 増分、デフォルトは 1
	/// @return `start` から `step` ずつ進む `n` 個の値。例えば `step(5, 3, 2)` は 5, 7, 9 を順に返します。
	template <Concept::Integral IndexType = int32>
	[[nodiscard]]
	constexpr auto step(IndexType start, IndexType n, IndexType step = 1) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	step_backward
	//
	////////////////////////////////////////////////////////////////

	/// @brief 0 以上 `n` 未満の整数を降順に列挙します。
	/// @tparam IndexType インデックスの整数型（既定は int32）
	/// @param n 要素数
	/// @return `n - 1` から 0 までの範囲。`n` が 0 の場合は空の範囲
	/// @remark `n` は 0 以上である必要があります。
	template <Concept::Integral IndexType = int32>
	[[nodiscard]]
	constexpr auto step_backward(IndexType n) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Range
	//
	////////////////////////////////////////////////////////////////

	/// @brief 始点と終点の両方を含む整数の範囲を返します。
	/// @tparam IndexType インデックスの整数型（既定は int32）
	/// @param from 範囲の開始値
	/// @param to 範囲の終点（含む）
	/// @return `from` から `to` までの整数を昇順にたどる範囲
	template <Concept::Integral IndexType = int32>
	[[nodiscard]]
	constexpr auto Range(IndexType from, IndexType to) noexcept;
}

# include "detail/Step.ipp"
