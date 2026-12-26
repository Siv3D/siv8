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
# include "Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GPUMemoryInfo
	//
	////////////////////////////////////////////////////////////////

	/// @brief アプリケーションの GPU メモリ使用状況
	/// @remark 統合メモリ環境では CPU と共有するメモリも対象です。
	/// @see Profiler::GetGPUMemoryInfo()
	struct GPUMemoryInfo
	{
		/// @brief 現在の GPU メモリ使用量（バイト）
		/// @remark D3D11 ではローカルメモリの使用量、Metal ではデバイスのリソース確保量です。
		uint64 usageBytes = 0;

		/// @brief 性能を維持するためのメモリ使用量の目安（バイト）
		/// @remark D3D11 では OS がアプリケーションに割り当てる予算、Metal では推奨ワーキングセットサイズです。
		/// 使用量がこの値を超えることがあります。差分から空き容量は求められません。
		uint64 budgetBytes = 0;
	};
}
