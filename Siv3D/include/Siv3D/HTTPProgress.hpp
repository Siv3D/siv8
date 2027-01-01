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
# include "Optional.hpp"

namespace s3d
{
	/// @brief HTTP 通信の進捗。リダイレクトに追従すると転送先での値に切り替わります。
	struct HTTPProgress
	{
		/// @brief 受信済みの本文のサイズ（バイト）
		int64 downloadedBytes = 0;

		/// @brief 送信済みの本文のサイズ（バイト）
		int64 uploadedBytes = 0;

		/// @brief 受信する本文の合計サイズ（バイト）。不明なら none
		Optional<int64> downloadTotalBytes = none;

		/// @brief 送信する本文の合計サイズ（バイト）。不明なら none
		Optional<int64> uploadTotalBytes = none;
	};
}
