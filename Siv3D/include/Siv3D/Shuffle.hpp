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

/// @file Shuffle.hpp
/// @brief 範囲の要素をその場でランダムに並べ替えます。
/// @details 要素数が 0 または 1 の場合、範囲は変化しません。2 以上でも元と同じ順序になることがあります。
/// @remark 乱数エンジンを省略すると、現在のスレッドの GetDefaultRNG() を使います。
/// 同じ初期順序から並べ替えを再現するには、同じシードで Reseed() し、同じ順に乱数を使います。

# pragma once
# include "Common.hpp"
# include "Random.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Shuffle
	//
	////////////////////////////////////////////////////////////////

	/// @brief 範囲の要素をその場でランダムに並べ替えます。
	/// @tparam Range 先頭と終端が同じ型で、ランダムアクセス可能な範囲の型
	/// @param range 要素を交換できる範囲
	template <class Range>
		requires std::permutable<std::ranges::iterator_t<Range>>
	void Shuffle(Range&& range);

	/// @brief 範囲の要素をその場でランダムに並べ替えます。
	/// @tparam Range 先頭と終端が同じ型で、ランダムアクセス可能な範囲の型
	/// @param range 要素を交換できる範囲
	/// @param urbg 使用する乱数エンジン
	template <class Range>
		requires std::permutable<std::ranges::iterator_t<Range>>
	void Shuffle(Range&& range, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 範囲 `[first, last)` の要素をその場でランダムに並べ替えます。
	/// @tparam RandomIt 要素を交換できるランダムアクセスイテレータの型
	/// @param first 範囲の先頭
	/// @param last 範囲の終端
	template <class RandomIt>
		requires std::permutable<RandomIt>
	void Shuffle(RandomIt first, RandomIt last);

	/// @brief 範囲 `[first, last)` の要素をその場でランダムに並べ替えます。
	/// @tparam RandomIt 要素を交換できるランダムアクセスイテレータの型
	/// @param first 範囲の先頭
	/// @param last 範囲の終端
	/// @param urbg 使用する乱数エンジン
	template <class RandomIt>
		requires std::permutable<RandomIt>
	void Shuffle(RandomIt first, RandomIt last, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/Shuffle.ipp"
