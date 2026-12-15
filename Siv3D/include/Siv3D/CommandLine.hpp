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
# include "Array.hpp"
# include "String.hpp"

/// @file
/// @brief プログラムの起動時に渡されたコマンドライン引数を取得します。

namespace s3d
{
	namespace System
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetArgc
		//
		////////////////////////////////////////////////////////////////

		/// @brief コマンドライン引数の個数を返します。
		/// @return 先頭のプログラム名を含む引数の個数
		[[nodiscard]]
		int32 GetArgc() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetArgv
		//
		////////////////////////////////////////////////////////////////

		/// @brief コマンドライン引数を C 文字列の配列で取得します。
		/// @return 配列の先頭要素へのポインタ。最初の要素はプログラム名です。
		/// @see GetCommandLineArgs()
		[[nodiscard]]
		char** GetArgv() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetCommandLineArgs
		//
		////////////////////////////////////////////////////////////////

		/// @brief コマンドライン引数を `String` の配列で取得します。
		/// @return 先頭にプログラム名を含む配列への参照
		/// @par 使用例
		/// プログラム名に続く最初の引数があれば表示します。
		/// @code
		/// const auto& args = System::GetCommandLineArgs();
		/// if (1 < args.size())
		/// {
		///     Print << args[1];
		/// }
		/// @endcode
		[[nodiscard]]
		const Array<String>& GetCommandLineArgs() noexcept;
	}
}
