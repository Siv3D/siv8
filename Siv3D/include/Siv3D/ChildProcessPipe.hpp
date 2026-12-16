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
# include "Types.hpp"

namespace s3d
{
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	ChildProcessPipe
	//
	////////////////////////////////////////////////////////////////

	/// @brief 子プロセスとのパイプ通信の方法
	enum class ChildProcessPipe : uint8
	{
		/// @brief パイプ通信を行わない
		None,

		/// @brief 子プロセスの標準出力を `ChildProcess::istream()` で読み取る
		ReadStdOut,

		/// @brief 子プロセスの標準入力に `ChildProcess::ostream()` で書き込む
		WriteStdIn,

		/// @brief 子プロセスの標準出力からの読み取りと、標準入力への書き込みの両方を行う
		ReadWrite,
	};

	/// @brief 子プロセスのパイプ設定を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value 子プロセスのパイプ設定
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, ChildProcessPipe value);
}
