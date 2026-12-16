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
# include <span>
# include "Byte.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MutableMappedMemoryView
	//
	////////////////////////////////////////////////////////////////

	/// @brief マップされたメモリを参照する書き込み可能なビュー
	/// @remark 所有権を持たない範囲です。コピーしてもマップの寿命は延びず、所有元のアンマップ・クローズ・破棄後は使用できません。
	struct MutableMappedMemoryView
	{
		/// @brief メモリの先頭アドレス
		void* data = nullptr;

		/// @brief メモリのサイズ（バイト）
		size_t size = 0;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭アドレスが nullptr でないかを返します。
		/// @return data が nullptr でない場合 true, それ以外の場合は false
		/// @remark 所有元のマップが存続しているかは検査しません。
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	asSpan
		//
		////////////////////////////////////////////////////////////////

		/// @brief マップした範囲をコピーせずに書き込み可能なバイト列として参照します。
		/// @return data を先頭とする size バイトの範囲。マップが解除されると無効になります。
		/// @pre size が正の場合、data は size バイトの有効な領域を指す必要があります。
		[[nodiscard]]
		std::span<Byte> asSpan() const noexcept;
	};
}

# include "detail/MutableMappedMemoryView.ipp"
