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
# include <array>
# include <random>
# include "Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	HardwareRNG
	//
	////////////////////////////////////////////////////////////////

	/// @brief `std::random_device` から疑似乱数エンジンのシードなどに使う乱数を取得します。
	/// @remark 乱数の供給源は標準ライブラリの実装に依存します。
	/// 乱数を繰り返し生成する場合は、`DefaultRNG rng;` としておくと初期化時にだけ `HardwareRNG` を使います。
	class HardwareRNG
	{
	public:

		/// @brief 乱数の取得に使うエンジンの型
		using engine_type = std::random_device;

		/// @brief 取得する乱数の符号なし整数型
		using result_type = engine_type::result_type;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 乱数を取得するための `std::random_device` を初期化します。
		/// @exception ... 初期化に失敗した場合、`std::random_device` が送出した例外を伝播します。
		[[nodiscard]]
		HardwareRNG() = default;

		////////////////////////////////////////////////////////////////
		//
		//	min, max
		//
		////////////////////////////////////////////////////////////////

		/// @brief 取得できる乱数の最小値を返します。
		/// @return 0
		[[nodiscard]]
		static constexpr result_type min() noexcept;

		/// @brief 取得できる乱数の最大値を返します。
		/// @return `result_type` で表せる最大値
		[[nodiscard]]
		static constexpr result_type max() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief 乱数を 1 つ取得します。
		/// @return `[min(), max()]` の範囲の整数
		/// @exception ... 取得に失敗した場合、`std::random_device` が送出した例外を伝播します。
		result_type operator ()();

		////////////////////////////////////////////////////////////////
		//
		//	generateSeeds
		//
		////////////////////////////////////////////////////////////////

		/// @brief 疑似乱数エンジンの初期化に使うシード値をまとめて取得します。
		/// @tparam N 取得するシード値の個数
		/// @return N 個の乱数を格納した配列。N が 0 の場合は空の配列
		/// @remark 乱数の取得時に例外が発生すると `std::terminate()` が呼ばれます。
		/// @par 使用例
		/// 4 個の乱数からシード列を作り、乱数エンジンを初期化します。
		/// @code
		/// const auto seeds = HardwareRNG{}.generateSeeds<4>();
		/// std::seed_seq sequence(seeds.begin(), seeds.end());
		/// DefaultRNG rng{ sequence };
		/// @endcode
		template <size_t N>
		std::array<result_type, N> generateSeeds() noexcept;

	private:

		engine_type m_engine;
	};
}

# include "detail/HardwareRNG.ipp"
