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
# include "String.hpp"
# include "Array.hpp"
# include "CSVParseErrorCode.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	CSVParseErrorReason
	//
	////////////////////////////////////////////////////////////////

	/// @brief CSV のパースエラーの詳細
	struct CSVParseErrorReason
	{
		/// @brief エラーの種類
		CSVParseErrorCode code = CSVParseErrorCode::InvalidReader;

		/// @brief エラーの概要
		String title;

		/// @brief エラーの位置
		Array<String> locations;

		/// @brief エラー解決のヒント
		String hint;

		/// @brief 行番号（1 始まり）
		size_t line = 1;

		/// @brief 行内の文字位置（1 始まり）
		size_t character = 1;

		/// @brief レコード番号（0 始まり）
		size_t row = 0;

		/// @brief カラム番号（0 始まり）
		size_t column = 0;

		/// @brief エラー情報を文字列に整形します。
		/// @return 整形された文字列
		[[nodiscard]]
		String format() const
		{
			String result = title;

			for (const auto& location : locations)
			{
				if (result)
				{
					result.push_back(U'\n');
				}

				result.append(location);
			}

			if (hint)
			{
				if (result)
				{
					result.push_back(U'\n');
				}

				result.append(hint);
			}

			return result;
		}
	};
}
