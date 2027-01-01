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
# include "String.hpp"
# include "XMLParseErrorCode.hpp"

namespace s3d
{
	/// @brief XML の読み込みエラーと入力中の位置
	struct XMLParseErrorReason
	{
		/// @brief エラーの種類
		XMLParseErrorCode code = XMLParseErrorCode::InvalidSyntax;

		/// @brief 失敗理由の説明
		String message;

		/// @brief ファイルのパスまたは指定した入力名。未指定時は空文字列
		FilePath path;

		/// @brief 行番号（1 始まり、不明な場合は 0）
		size_t line = 0;

		/// @brief 行内の文字位置（1 始まり、不明な場合は 0）
		size_t character = 0;

		/// @brief 入力名、位置と理由をまとめた表示用の文字列を返します。
		[[nodiscard]]
		String format() const;

		friend void Formatter(FormatData& formatData, const XMLParseErrorReason& error);
	};
}
