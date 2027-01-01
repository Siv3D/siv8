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

/// @file DiscreteDistribution.hpp
/// @brief 重みに応じてインデックスや要素を選びます。
/// @details
/// DiscreteSample() では、先頭から順に各要素に重みが対応します。
/// 乱数エンジンを省略すると、現在のスレッドの既定の乱数エンジンを使います。

# pragma once
# include <iterator>
# include <span>
# include "Common.hpp"
# include "Array.hpp"
# include "Random.hpp"
SIV3D_DISABLE_MSVC_WARNINGS_PUSH(6294)
# include <ThirdParty/absl/random/discrete_distribution.h>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	DiscreteDistribution
	//
	////////////////////////////////////////////////////////////////

	/// @brief 重みに比例する確率で、0 から始まるインデックスを選ぶ離散分布です。
	/// @pre 重みはすべて 0 以上とし、重みを 1 つ以上指定する場合は合計を `double` の正の有限値にしてください。
	/// @remark 重みの範囲が空の場合は、常に 0 を返す要素数 1 の分布になります。
	/// @remark 作成時にすべての重みを読み取ります。同じ重みで繰り返し抽選するときは、分布を再利用してください。
	/// @par 使用例
	/// 同じ重みを使って、インデックスと得点を別々に抽選します。
	/// @code
	/// DiscreteDistribution weights{ 6.0, 3.0, 1.0 };
	/// const size_t index = weights(GetDefaultRNG()); // 0、1、2 をそれぞれ 60%、30%、10% の確率で選ぶ
	/// const int32 points = DiscreteSample({ 10, 20, 50 }, weights);
	/// @endcode
	class DiscreteDistribution
	{
	public:

		/// @brief 選ばれたインデックスの型
		using result_type = size_t;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 常に 0 を返す要素数 1 の分布を作成します。
		[[nodiscard]]
		DiscreteDistribution() = default;

		/// @brief 重みのリストから分布を作成します。
		/// @param weights インデックス順に並べた重み
		[[nodiscard]]
		explicit DiscreteDistribution(std::initializer_list<double> weights);

		/// @brief 配列の重みから分布を作成します。
		/// @param weights インデックス順に並べた重み
		[[nodiscard]]
		explicit DiscreteDistribution(std::span<const double> weights);

		/// @brief 範囲 `[begin, end)` の重みから分布を作成します。
		/// @tparam Iterator 重みを読み取る入力イテレータの型
		/// @param begin 重みの先頭
		/// @param end 重みの終端
		template <class Iterator>
		[[nodiscard]]
		explicit DiscreteDistribution(Iterator begin, Iterator end);

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 重みのリストから分布を作り直します。
		/// @param weights インデックス順に並べた新しい重み
		/// @return *this
		DiscreteDistribution& operator =(std::initializer_list<double> weights);

		/// @brief 配列の重みから分布を作り直します。
		/// @param weights インデックス順に並べた新しい重み
		/// @return *this
		DiscreteDistribution& operator =(std::span<const double> weights);

		////////////////////////////////////////////////////////////////
		//
		//	probabilities
		//
		////////////////////////////////////////////////////////////////

		/// @brief 各インデックスが選ばれる確率を返します。
		/// @return インデックス順に並べた確率の配列。例えば重みが `{ 1.0, 3.0 }` なら `{ 0.25, 0.75 }`
		[[nodiscard]]
		Array<double> probabilities() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief 分布に従ってインデックスを 1 つ選びます。
		/// @param urbg 使用する乱数エンジン
		/// @return 選ばれたインデックス（0 以上 size() 未満）
		result_type operator ()(Concept::UniformRandomBitGenerator auto&& urbg);

		////////////////////////////////////////////////////////////////
		//
		//	min, max
		//
		////////////////////////////////////////////////////////////////

		/// @brief 分布の先頭のインデックスを返します。
		/// @return 0
		[[nodiscard]]
		size_t min() const;

		/// @brief 分布の末尾のインデックスを返します。
		/// @return `size() - 1`
		[[nodiscard]]
		size_t max() const;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 分布の要素数を返します。
		/// @return 重みが 0 の要素も含めた個数（1 以上）
		[[nodiscard]]
		size_t size() const;

	private:

		using distribution_type = absl::discrete_distribution<size_t>;

		distribution_type m_distribution;
	};

	////////////////////////////////////////////////////////////////
	//
	//	DiscreteSample
	//
	////////////////////////////////////////////////////////////////

	/// @brief 範囲 `[begin, end)` から重みに従って要素を 1 つ選びます。
	/// @anchor discrete_sample_iterators
	/// @tparam Iterator 入力イテレータの型
	/// @param begin 範囲の先頭
	/// @param end 範囲の終端
	/// @param weight 範囲と同じ要素数の分布
	/// @return 選んだ位置のイテレータ `it` に対する `*it`。参照の場合はそのまま参照を返します。
	/// @remark 単一走査の入力では選んだ位置まで読み進めます。参照を返す場合は、イテレータの破棄後も参照先が有効である必要があります。
	template <class Iterator>
	[[nodiscard]]
	decltype(auto) DiscreteSample(Iterator begin, Iterator end, DiscreteDistribution& weight);

	/// @brief 範囲 `[begin, end)` から重みに従って要素を 1 つ選びます。
	/// @tparam Iterator 入力イテレータの型
	/// @param begin 範囲の先頭
	/// @param end 範囲の終端
	/// @param weight 範囲と同じ要素数の分布
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ位置のイテレータ `it` に対する `*it`。参照の場合はそのまま参照を返します。
	/// @see @ref discrete_sample_iterators "単一走査の入力と参照の寿命"
	template <class Iterator>
	[[nodiscard]]
	decltype(auto) DiscreteSample(Iterator begin, Iterator end, DiscreteDistribution& weight, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief コンテナから重みに従って要素を 1 つ選びます。
	/// @tparam Container コンテナの型
	/// @param c `weight.size()` 個の要素を持つコンテナ
	/// @param weight 各要素の重みに基づく分布
	/// @return 選んだ位置のイテレータ `it` に対する `*it`。通常は要素への const 参照
	template <class Container>
	[[nodiscard]]
	decltype(auto) DiscreteSample(const Container& c SIV3D_LIFETIMEBOUND, DiscreteDistribution& weight);

	/// @brief コンテナから重みに従って要素を 1 つ選びます。
	/// @tparam Container コンテナの型
	/// @param c `weight.size()` 個の要素を持つコンテナ
	/// @param weight 各要素の重みに基づく分布
	/// @param urbg 使用する乱数エンジン
	/// @return 選んだ位置のイテレータ `it` に対する `*it`。通常は要素への const 参照
	template <class Container>
	[[nodiscard]]
	decltype(auto) DiscreteSample(const Container& c SIV3D_LIFETIMEBOUND, DiscreteDistribution& weight, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief リストから重みに従って要素を 1 つ選びます。
	/// @tparam Type 要素の型
	/// @param ilist `weight.size()` 個の要素を持つリスト
	/// @param weight 各要素の重みに基づく分布
	/// @return 選ばれた要素のコピー
	template <class Type>
	[[nodiscard]]
	auto DiscreteSample(std::initializer_list<Type> ilist, DiscreteDistribution& weight);

	/// @brief リストから重みに従って要素を 1 つ選びます。
	/// @tparam Type 要素の型
	/// @param ilist `weight.size()` 個の要素を持つリスト
	/// @param weight 各要素の重みに基づく分布
	/// @param urbg 使用する乱数エンジン
	/// @return 選ばれた要素のコピー
	template <class Type>
	[[nodiscard]]
	auto DiscreteSample(std::initializer_list<Type> ilist, DiscreteDistribution& weight, Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/DiscreteDistribution.ipp"
