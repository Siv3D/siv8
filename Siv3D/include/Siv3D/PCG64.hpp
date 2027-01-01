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
# include <concepts>
# include <type_traits>
# include "HardwareRNG.hpp"
SIV3D_DISABLE_MSVC_WARNINGS_PUSH(4244)
# include <ThirdParty/pcg/pcg_random.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	namespace PRNG
	{
		////////////////////////////////////////////////////////////////
		//
		//	PCG64
		//
		////////////////////////////////////////////////////////////////

		/// @brief 64 ビットの符号なし整数を生成する疑似乱数エンジンです。
		/// @remark 同じシードで初期化し、同じ順序で乱数を生成すると、同じ乱数列が得られます。
		/// 例えば `DefaultRNG rng{ 12345 };` をループの前に作り、`Random(1, 6, rng)` のように繰り返し使います。
		/// エンジンをコピーすると、コピーした時点から同じ乱数列を独立に生成できます。
		class PCG64
		{
		public:

			/// @brief 乱数列の続きから再開するために保存する状態の型
			using state_type	= pcg64;

			/// @brief `operator ()` が返す 64 ビットの符号なし整数型
			using result_type	= state_type::result_type;

			////////////////////////////////////////////////////////////////
			//
			//	(constructor)
			//
			////////////////////////////////////////////////////////////////

			/// @brief `HardwareRNG` から取得した乱数で初期化します。
			/// @remark `HardwareRNG` の初期化や乱数の取得時に例外が発生すると `std::terminate()` が呼ばれます。
			[[nodiscard]]
			PCG64() noexcept;

			/// @brief 整数のシード値で初期化します。
			/// @param seed シード値
			[[nodiscard]]
			explicit PCG64(uint64 seed) noexcept;

			/// @brief シード列が生成する値で初期化します。
			/// @tparam SeedSequence シード列の型
			/// @param seedSequence `std::seed_seq` など、`generate()` で初期化用の値を生成できるシード列
			template <class SeedSequence>
				requires (not std::same_as<std::remove_cvref_t<SeedSequence>, PCG64>
					&& not (std::integral<std::remove_cvref_t<SeedSequence>> && (sizeof(SeedSequence) <= sizeof(uint64))))
			[[nodiscard]]
			explicit PCG64(SeedSequence&& seedSequence) noexcept;

			/// @brief 保存した状態から乱数生成を再開できるエンジンを作成します。
			/// @param state serialize() で取得した状態
			[[nodiscard]]
			explicit PCG64(state_type state) noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	seed
			//
			////////////////////////////////////////////////////////////////

			/// @brief 整数のシード値で再初期化し、乱数列の先頭に戻ります。
			/// @param seed 新しいシード値
			void seed(uint64 seed) noexcept;

			/// @brief シード列が生成する値で再初期化します。
			/// @tparam SeedSequence シード列の型
			/// @param seedSequence `std::seed_seq` などのシード列
			template <class SeedSequence>
			void seed(SeedSequence&& seedSequence) noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	operator ()
			//
			////////////////////////////////////////////////////////////////

			/// @brief 乱数列を 1 つ進め、整数の乱数を返します。
			/// @return `[min(), max()]` の範囲の 64 ビット符号なし整数
			result_type operator ()() noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	generateReal
			//
			////////////////////////////////////////////////////////////////

			/// @brief 乱数列を 1 つ進め、浮動小数点数の乱数を返します。
			/// @return `[0.0, 1.0)` の範囲の一様乱数
			[[nodiscard]]
			double generateReal() noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	min, max
			//
			////////////////////////////////////////////////////////////////

			/// @brief 生成する乱数の最小値を返します。
			/// @return 0
			[[nodiscard]]
			static constexpr result_type min() noexcept;

			/// @brief 生成する乱数の最大値を返します。
			/// @return `uint64` で表せる最大値
			[[nodiscard]]
			static constexpr result_type max() noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	serialize
			//
			////////////////////////////////////////////////////////////////

			/// @brief 乱数列を進めずに、現在の状態を取得します。
			/// @return エンジンの状態のコピー
			/// @remark `const auto state = rng.serialize();` で保存し、`rng.deserialize(state);` でその時点に戻れます。
			[[nodiscard]]
			state_type serialize() const noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	deserialize
			//
			////////////////////////////////////////////////////////////////

			/// @brief 保存した状態を復元し、保存時点の続きから乱数を生成できるようにします。
			/// @param state serialize() で取得した状態
			void deserialize(state_type state) noexcept;

			////////////////////////////////////////////////////////////////
			//
			//	operator ==
			//
			////////////////////////////////////////////////////////////////

			/// @brief 2 つの乱数エンジンの状態を比較します。
			/// @param lhs 比較する乱数エンジン
			/// @param rhs 比較するもう一方の乱数エンジン
			/// @return 状態が等しい場合は `true`
			[[nodiscard]]
			friend bool operator ==(const PCG64& lhs, const PCG64& rhs) noexcept
			{
				return (lhs.m_state == rhs.m_state);
			}

		private:

			state_type m_state;
		};
	}
}

# include "detail/PCG64.ipp"
