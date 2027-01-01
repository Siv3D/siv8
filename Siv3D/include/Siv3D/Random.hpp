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

/// @file Random.hpp
/// @brief 一様乱数や、指定した確率で `true` になる真偽値を生成します。
/// @details
/// このヘッダの乱数生成関数は、乱数エンジンを省略すると現在のスレッドの GetDefaultRNG() を使います。
/// 引数 `urbg` に渡した乱数エンジンはコピーせずに使います。
///
/// 浮動小数点数の範囲を指定するときは、両端の値と範囲の幅がその型の有限値に収まるようにしてください。
/// 上限を含める場合は、上限をその次に大きい表現可能な値にしても、この条件を満たすようにしてください。
///
/// @par 範囲の端を含めるかどうか
/// `Random()` は引数の型で上限の扱いが変わります。ほかの 4 関数は型によらず区間の両端の扱いを指定できます。
/// @code
/// const int32 die = Random(1, 6);           // 1, 2, 3, 4, 5, 6
/// const double x = Random(1.0, 6.0);        // 1.0 以上 6.0 未満
/// const int32 a = RandomOpen(1, 6);         // 2, 3, 4, 5
/// const int32 b = RandomClosed(1, 6);       // 1, 2, 3, 4, 5, 6
/// const int32 c = RandomOpenClosed(1, 6);   // 2, 3, 4, 5, 6
/// const int32 d = RandomClosedOpen(1, 6);   // 1, 2, 3, 4, 5
/// @endcode

# pragma once
# include "Common.hpp"
# include "Concepts.hpp"
# include "PCG64.hpp"
# include "Distribution.hpp"
# include "Number.hpp"

namespace s3d
{
	/// @brief Siv3D の既定の乱数エンジンの型（`PRNG::PCG64`）
	/// @remark ゲームの進行と演出などで乱数列を分けるには、用途ごとにエンジンを用意して乱数生成関数に渡します。
	/// @see PRNG::PCG64
	using DefaultRNG = PRNG::PCG64;

	////////////////////////////////////////////////////////////////
	//
	//	GetDefaultRNG
	//
	////////////////////////////////////////////////////////////////

	/// @brief 現在のスレッドで共有する既定の乱数エンジンを取得します。
	/// @return このスレッドが終了するまで有効な乱数エンジンへの参照
	/// @remark `auto& rng = GetDefaultRNG();` で同じエンジンを使い、`auto rng = GetDefaultRNG();` で現在の状態をコピーできます。
	[[nodiscard]]
	DefaultRNG& GetDefaultRNG() noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Reseed
	//
	////////////////////////////////////////////////////////////////

	/// @brief 現在のスレッドの既定の乱数エンジンをシード値で再初期化します。
	/// @param seed 新しいシード値
	/// @remark 同じ環境で同じシード値を設定し、同じ引数で同じ順に乱数を生成すると、同じ乱数列を再現できます。
	///
	/// @code
	/// Reseed(uint64{ 12345 });
	/// const int32 first = Random(1, 6);
	/// Reseed(uint64{ 12345 });
	/// const int32 again = Random(1, 6); // first と同じ値
	/// @endcode
	void Reseed(uint64 seed) noexcept;

	/// @brief 現在のスレッドの既定の乱数エンジンをシード列で再初期化します。
	/// @tparam SeedSequence シード列の型
	/// @param seedSequence `std::seed_seq` など、`generate()` で初期化用の値を生成できるシード列
	template <class SeedSequence>
	void Reseed(SeedSequence&& seedSequence) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Random
	//
	////////////////////////////////////////////////////////////////

	/// @brief 0 以上 1 未満の実数を一様に選びます。
	/// @return `[0.0, 1.0)` の一様乱数
	double Random() noexcept;

	/// @brief 0 以上 1 未満の実数を一様に選びます。
	/// @param urbg 使用する乱数エンジン
	/// @return `[0.0, 1.0)` の一様乱数
	[[nodiscard]]
	double Random(Concept::UniformRandomBitGenerator auto&& urbg) noexcept;

	/// @brief 指定した範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 上限値（min 以上）
	/// @return 整数型では `[min, max]`、浮動小数点数型では `[min, max)` の乱数。両端が等しい場合はその値
	/// @remark 真偽値の生成には RandomBool() を使います。
	template <Concept::Number Number>
	[[nodiscard]]
	Number Random(Number min, Number max);

	/// @brief 指定した範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 上限値（min 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 整数型では `[min, max]`、浮動小数点数型では `[min, max)` の乱数。両端が等しい場合はその値
	template <Concept::Number Number>
	[[nodiscard]]
	Number Random(Number min, Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	/// @brief 0 を下限として一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param max 上限値（0 以上）
	/// @return 整数型では `[0, max]`、浮動小数点数型では `[0, max)` の乱数。max が 0 の場合は 0
	template <Concept::Number Number>
	[[nodiscard]]
	Number Random(Number max);

	/// @brief 0 を下限として一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param max 上限値（0 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 整数型では `[0, max]`、浮動小数点数型では `[0, max)` の乱数。max が 0 の場合は 0
	template <Concept::Number Number>
	[[nodiscard]]
	Number Random(Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomOpen
	//
	////////////////////////////////////////////////////////////////

	/// @brief 両端を除く範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 下限値
	/// @param max 上限値
	/// @pre min より大きく max 未満の値を `Number` で少なくとも 1 つ表現できること。
	/// @return `(min, max)` の一様乱数
	template <Concept::Number Number>
	[[nodiscard]]
	Number RandomOpen(Number min, Number max);

	/// @brief 両端を除く範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 下限値
	/// @param max 上限値
	/// @param urbg 使用する乱数エンジン
	/// @pre min より大きく max 未満の値を `Number` で少なくとも 1 つ表現できること。
	/// @return `(min, max)` の一様乱数
	template <Concept::Number Number>
	[[nodiscard]]
	Number RandomOpen(Number min, Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomClosed
	//
	////////////////////////////////////////////////////////////////

	/// @brief 両端を含む範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 最大値（min 以上）
	/// @return 整数型でも浮動小数点数型でも `[min, max]` の一様乱数。両端が等しい場合はその値
	template <Concept::Number Number>
	[[nodiscard]]
	Number RandomClosed(Number min, Number max);

	/// @brief 両端を含む範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 最大値（min 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return 整数型でも浮動小数点数型でも `[min, max]` の一様乱数。両端が等しい場合はその値
	template <Concept::Number Number>
	[[nodiscard]]
	Number RandomClosed(Number min, Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomOpenClosed
	//
	////////////////////////////////////////////////////////////////

	/// @brief 下限を除き、上限を含む範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 下限値
	/// @param max 最大値（min より大きい値）
	/// @return `(min, max]` の一様乱数
	template <Concept::Number Number>
	[[nodiscard]]
	Number RandomOpenClosed(Number min, Number max);

	/// @brief 下限を除き、上限を含む範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 下限値
	/// @param max 最大値（min より大きい値）
	/// @param urbg 使用する乱数エンジン
	/// @return `(min, max]` の一様乱数
	template <Concept::Number Number>
	Number RandomOpenClosed(Number min, Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomClosedOpen
	//
	////////////////////////////////////////////////////////////////

	/// @brief 下限を含み、上限を除く範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 上限値（整数型では min より大きい値、浮動小数点数型では min 以上）
	/// @return `[min, max)` の一様乱数。浮動小数点数型で両端が等しい場合はその値
	/// @remark 要素数が n の空でない配列のインデックスは `RandomClosedOpen<size_t>(0, n)` で選べます。
	template <Concept::Number Number>
	Number RandomClosedOpen(Number min, Number max);

	/// @brief 下限を含み、上限を除く範囲から一様に乱数を生成します。
	/// @tparam Number 生成する乱数の型（`bool` を除く）
	/// @param min 最小値
	/// @param max 上限値（整数型では min より大きい値、浮動小数点数型では min 以上）
	/// @param urbg 使用する乱数エンジン
	/// @return `[min, max)` の一様乱数。浮動小数点数型で両端が等しい場合はその値
	template <Concept::Number Number>
	Number RandomClosedOpen(Number min, Number max, Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomBool
	//
	////////////////////////////////////////////////////////////////

	/// @brief 指定した確率で `true` を返します。
	/// @param p `true` になる確率（0.0 以上 1.0 以下）
	/// @return 確率 p で `true`、確率 1 − p で `false`
	/// @remark `RandomBool()` では 50%、`RandomBool(0.25)` では 25% の確率で `true` になります。
	[[nodiscard]]
	bool RandomBool(double p = 0.5) noexcept;

	/// @brief 指定した確率で `true` を返します。
	/// @param p `true` になる確率（0.0 以上 1.0 以下）
	/// @param urbg 使用する乱数エンジン
	/// @return 確率 p で `true`、確率 1 − p で `false`
	[[nodiscard]]
	bool RandomBool(double p, Concept::UniformRandomBitGenerator auto&& urbg) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint8
	//
	////////////////////////////////////////////////////////////////

	/// @brief `uint8` 型の全範囲から一様に乱数を生成します。
	/// @return `[0, 255]` の一様乱数
	[[nodiscard]]
	uint8 RandomUint8();

	/// @brief `uint8` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[0, 255]` の一様乱数
	[[nodiscard]]
	uint8 RandomUint8(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint16
	//
	////////////////////////////////////////////////////////////////

	/// @brief `uint16` 型の全範囲から一様に乱数を生成します。
	/// @return `[0, 65535]` の一様乱数
	[[nodiscard]]
	uint16 RandomUint16();

	/// @brief `uint16` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[0, 65535]` の一様乱数
	[[nodiscard]]
	uint16 RandomUint16(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint32
	//
	////////////////////////////////////////////////////////////////

	/// @brief `uint32` 型の全範囲から一様に乱数を生成します。
	/// @return `[0, Largest<uint32>]` の一様乱数
	[[nodiscard]]
	uint32 RandomUint32();

	/// @brief `uint32` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[0, Largest<uint32>]` の一様乱数
	[[nodiscard]]
	uint32 RandomUint32(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint64
	//
	////////////////////////////////////////////////////////////////

	/// @brief `uint64` 型の全範囲から一様に乱数を生成します。
	/// @return `[0, Largest<uint64>]` の一様乱数
	[[nodiscard]]
	uint64 RandomUint64();

	/// @brief `uint64` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[0, Largest<uint64>]` の一様乱数
	[[nodiscard]]
	uint64 RandomUint64(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt8
	//
	////////////////////////////////////////////////////////////////

	/// @brief `int8` 型の全範囲から一様に乱数を生成します。
	/// @return `[-128, 127]` の一様乱数
	[[nodiscard]]
	int8 RandomInt8();

	/// @brief `int8` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[-128, 127]` の一様乱数
	[[nodiscard]]
	int8 RandomInt8(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt16
	//
	////////////////////////////////////////////////////////////////

	/// @brief `int16` 型の全範囲から一様に乱数を生成します。
	/// @return `[-32768, 32767]` の一様乱数
	[[nodiscard]]
	int16 RandomInt16();

	/// @brief `int16` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[-32768, 32767]` の一様乱数
	[[nodiscard]]
	int16 RandomInt16(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt32
	//
	////////////////////////////////////////////////////////////////

	/// @brief `int32` 型の全範囲から一様に乱数を生成します。
	/// @return `[Smallest<int32>, Largest<int32>]` の一様乱数
	[[nodiscard]]
	int32 RandomInt32();

	/// @brief `int32` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[Smallest<int32>, Largest<int32>]` の一様乱数
	[[nodiscard]]
	int32 RandomInt32(Concept::UniformRandomBitGenerator auto&& urbg);

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt64
	//
	////////////////////////////////////////////////////////////////

	/// @brief `int64` 型の全範囲から一様に乱数を生成します。
	/// @return `[Smallest<int64>, Largest<int64>]` の一様乱数
	[[nodiscard]]
	int64 RandomInt64();

	/// @brief `int64` 型の全範囲から一様に乱数を生成します。
	/// @param urbg 使用する乱数エンジン
	/// @return `[Smallest<int64>, Largest<int64>]` の一様乱数
	[[nodiscard]]
	int64 RandomInt64(Concept::UniformRandomBitGenerator auto&& urbg);
}

# include "detail/Random.ipp"
