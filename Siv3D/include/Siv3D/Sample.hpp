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
# include <iterator>
# include <type_traits>
# include <ranges>
# include "Concepts.hpp"
# include "Random.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	Sample
	//
	////////////////////////////////////////////////////////////////

	/// @brief 範囲 `[first, last)` からランダムに要素を抽出し、出力先に書き込みます。
	/// @anchor sample_selection
	/// @tparam PopIt 入力イテレータの型
	/// @tparam SampleIt 出力イテレータの型
	/// @tparam Diff 抽出数を表す整数型
	/// @tparam URBG 乱数エンジンの型
	/// @param first 入力範囲の先頭
	/// @param last 入力範囲の終端
	/// @param out 抽出した要素を書き込める出力先の先頭
	/// @param count 抽出数。入力の要素数を超えるときは全要素を抽出します。
	/// @param rng 使用する乱数エンジン
	/// @pre 出力への書き込みで入力イテレータが無効になったり、未読の要素が変わったりしないようにしてください。
	/// @return 書き込んだ範囲の終端。入力が空または `count <= 0` の場合は、何も書き込まずに `out` を返します。
	/// @remark 入力の各位置は最大 1 回だけ選ばれます。同じ値が複数の位置にあれば、複数回選ばれることがあります。
	/// 入力が前方イテレータ以上なら、選んだ要素を元の順序で書き込みます。
	/// 入力が 1 回しか走査できない場合は、ランダムアクセス可能な出力先が必要で、出力順は保証されません。
	/// @remark 配列から 1 個だけ抽出する場合も、末尾まで走査することがあります。
	/// 空でない配列から 1 要素への参照を得るには、直接その位置を選ぶ `Choice(array, rng)` が使えます。
	template <std::input_iterator PopIt, class SampleIt, std::integral Diff, Concept::UniformRandomBitGenerator URBG>
	SampleIt Sample(PopIt first, PopIt last, SampleIt out, Diff count, URBG& rng);

	/// @brief 範囲からランダムに要素を抽出し、出力先に書き込みます。
	/// @tparam R 先頭と終端が同じ型の入力範囲
	/// @tparam SampleIt 出力イテレータの型
	/// @tparam Diff 抽出数を表す整数型
	/// @tparam URBG 乱数エンジンの型
	/// @param r 入力範囲
	/// @param out 抽出した要素を書き込める出力先の先頭
	/// @param count 抽出数。入力の要素数を超えるときは全要素を抽出します。
	/// @param rng 使用する乱数エンジン
	/// @return 書き込んだ範囲の終端。入力が空または `count <= 0` の場合は、何も書き込まずに `out` を返します。
	/// @see @ref sample_selection "抽出方法、出力先の条件、出力順と 1 要素だけ選ぶ場合のコスト"
	/// @par 使用例
	/// 選んだ要素を別の配列に追加します。
	/// @code
	/// const Array<int32> values{ 10, 20, 30 };
	/// Array<int32> picked;
	/// Sample(values, std::back_inserter(picked), 2, GetDefaultRNG());
	/// // picked は { 10, 20 }, { 10, 30 }, { 20, 30 } のいずれか
	/// @endcode
	template <std::ranges::input_range R, class SampleIt, std::integral Diff, Concept::UniformRandomBitGenerator URBG>
	SampleIt Sample(R&& r, SampleIt out, Diff count, URBG& rng);
}

# include "detail/Sample.ipp"
