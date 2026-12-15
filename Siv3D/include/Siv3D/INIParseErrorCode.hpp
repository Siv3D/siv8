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
	struct FormatData;

	////////////////////////////////////////////////////////////////
	//
	//	INIParseErrorCode
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI のパースエラーの種類
	enum class INIParseErrorCode : uint8
	{
		/// @brief Reader が無効です。
		InvalidReader,

		/// @brief 入力の文字エンコーディングが不正です。
		InvalidEncoding,

		/// @brief CR 単独の改行が出現しました。
		BareCR,

		/// @brief セクションの閉じ `]` がありません。
		MissingClosingBracket,

		/// @brief セクション名が空です。
		EmptySectionName,

		/// @brief セクション宣言の後に予期しない文字があります。
		UnexpectedCharacterAfterSection,

		/// @brief キーと値を区切る `=` がありません。
		MissingAssignment,

		/// @brief キーが空です。
		EmptyKey,

		/// @brief セクションが重複しています。
		DuplicateSection,

		/// @brief キーが重複しています。
		DuplicateKey,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI のパースエラーの種類を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value INI のパースエラーの種類
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, INIParseErrorCode value);
}
