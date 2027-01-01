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
# include <ThirdParty/Xoshiro-cpp/XoshiroCpp.hpp>
# include "Common.hpp"
# include "PCG64.hpp"

namespace s3d
{
	/// @brief シード値を指定して同じ乱数列を再現できる疑似乱数エンジンです。
	/// @remark シード値を省略すると、PCG64 は HardwareRNG で初期化し、
	/// SplitMix64、Xoshiro 系、Xoroshiro 系は固定のシード値で初期化します。
	/// どのエンジンも `serialize()` で状態を保存し、`deserialize()` でその続きから再開できます。
	/// @remark Xoshiro 系と Xoroshiro 系に状態を配列で指定するときは、少なくとも 1 要素を 0 以外にしてください。
	/// 全要素が 0 の場合、出力が常に 0 になります。
	namespace PRNG
	{
		/// @brief 64 ビットの状態から 64 ビットの符号なし整数を生成する SplitMix64 です。
		/// @remark `generateSeedSequence<N>()` で、他のエンジンの初期化に使うシード値を N 個まとめて取得できます。
		using SplitMix64			= XoshiroCpp::SplitMix64;

		/// @brief 256 ビットの状態から 64 ビットの符号なし整数を生成する `xoshiro256+` です。
		using Xoshiro256Plus		= XoshiroCpp::Xoshiro256Plus;

		/// @brief 256 ビットの状態から 64 ビットの符号なし整数を生成する `xoshiro256++` です。
		using Xoshiro256PlusPlus	= XoshiroCpp::Xoshiro256PlusPlus;

		/// @brief 256 ビットの状態から 64 ビットの符号なし整数を生成する `xoshiro256**` です。
		using Xoshiro256StarStar	= XoshiroCpp::Xoshiro256StarStar;

		/// @brief 128 ビットの状態から 64 ビットの符号なし整数を生成する `xoroshiro128+` です。
		using Xoroshiro128Plus		= XoshiroCpp::Xoroshiro128Plus;

		/// @brief 128 ビットの状態から 64 ビットの符号なし整数を生成する `xoroshiro128++` です。
		using Xoroshiro128PlusPlus	= XoshiroCpp::Xoroshiro128PlusPlus;

		/// @brief 128 ビットの状態から 64 ビットの符号なし整数を生成する `xoroshiro128**` です。
		using Xoroshiro128StarStar	= XoshiroCpp::Xoroshiro128StarStar;

		/// @brief 128 ビットの状態から 32 ビットの符号なし整数を生成する `xoshiro128+` です。
		using Xoshiro128Plus		= XoshiroCpp::Xoshiro128Plus;

		/// @brief 128 ビットの状態から 32 ビットの符号なし整数を生成する `xoshiro128++` です。
		using Xoshiro128PlusPlus	= XoshiroCpp::Xoshiro128PlusPlus;

		/// @brief 128 ビットの状態から 32 ビットの符号なし整数を生成する `xoshiro128**` です。
		using Xoshiro128StarStar	= XoshiroCpp::Xoshiro128StarStar;
	}
}
