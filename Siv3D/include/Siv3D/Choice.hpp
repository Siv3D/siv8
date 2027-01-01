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

/// @file Choice.hpp
/// @brief 空でない範囲から 1 要素を等確率で選びます。
/// @details 同じ値が複数の位置にあれば、それぞれが抽選の対象になります。
/// 範囲の終端と先頭の差から要素数を取得でき、イテレータから要素への左辺値参照を取得できる必要があります。
/// 配列から選んだ要素への参照は、元の配列を破棄したり、その領域を再確保したりすると無効になります。
/// @remark 乱数エンジンを省略すると、現在のスレッドの GetDefaultRNG() を使います。
/// Reseed() でシードを設定すると、Random() などと同じ乱数列を使って抽選できます。

# pragma once
# include "Common.hpp"
# include "Random.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Choice
	//
	////////////////////////////////////////////////////////////////

	/// @brief 範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @return 選んだ要素への参照
	/// @par 使用例
	/// ランダムに選んだ 1 人の得点を 1 点増やします。
	/// @code
	/// Array<int32> scores{ 0, 0, 0 };
	/// ++Choice(scores);
	/// @endcode
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	auto& Choice(Range& range);

	/// @brief 範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @return 選んだ要素への const 参照
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	const auto& Choice(const Range& range);

	/// @brief 一時的な範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @return 選んだ要素のコピー
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	auto Choice(Range&& range);

	/// @brief 初期化リストから 1 要素を等確率で選びます。
	/// @tparam Type 要素の型
	/// @param list 空でない初期化リスト
	/// @return 選んだ要素のコピー
	/// @remark 例えば `Choice({ 1, 1, 2 })` は確率 2/3 で 1、確率 1/3 で 2 を返します。
	template <class Type>
	[[nodiscard]]
	Type Choice(std::initializer_list<Type> list);

	/// @brief 範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ要素への参照
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	auto& Choice(Range& range, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ要素への const 参照
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	const auto& Choice(const Range& range, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 一時的な範囲から 1 要素を等確率で選びます。
	/// @tparam Range ランダムアクセス可能な範囲の型
	/// @param range 空でない範囲
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ要素のコピー
	template <std::ranges::random_access_range Range>
	[[nodiscard]]
	auto Choice(Range&& range, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 初期化リストから 1 要素を等確率で選びます。
	/// @tparam Type 要素の型
	/// @param list 空でない初期化リスト
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ要素のコピー
	template <class Type>
	[[nodiscard]]
	auto Choice(std::initializer_list<Type> list, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 空でない範囲 `[first, last)` から 1 要素を等確率で選びます。
	/// @tparam RandomIt ランダムアクセスイテレータの型
	/// @tparam Sentinel `last - first` で要素数を取得できる終端の型
	/// @param first 範囲の先頭
	/// @param last 範囲の終端
	/// @return 選んだ要素への参照。`*first` が const 参照なら const 参照
	template <std::random_access_iterator RandomIt, std::sentinel_for<RandomIt> Sentinel>
	[[nodiscard]]
	auto& Choice(RandomIt first, Sentinel last);

	/// @brief 空でない範囲 `[first, last)` から 1 要素を等確率で選びます。
	/// @tparam RandomIt ランダムアクセスイテレータの型
	/// @tparam Sentinel `last - first` で要素数を取得できる終端の型
	/// @param first 範囲の先頭
	/// @param last 範囲の終端
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ要素への参照。`*first` が const 参照なら const 参照
	template <std::random_access_iterator RandomIt, std::sentinel_for<RandomIt> Sentinel>
	[[nodiscard]]
	auto& Choice(RandomIt first, Sentinel last, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/Choice.ipp"
