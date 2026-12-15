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
	//	CSVParseErrorCode
	//
	////////////////////////////////////////////////////////////////

	/// @brief CSV のパースエラーの種類
	enum class CSVParseErrorCode : uint8
	{
		/// @brief Reader が無効です。
		InvalidReader,

		/// @brief 入力の文字エンコーディングが不正です。
		InvalidEncoding,

		/// @brief quote されていないフィールド内に `"` が出現しました。
		UnexpectedQuoteInUnquotedField,

		/// @brief 閉じ quote の後に、comma または改行以外の文字が出現しました。
		UnexpectedCharacterAfterClosingQuote,

		/// @brief quote されたフィールドが閉じられていません。
		UnterminatedQuotedField,

		/// @brief CR 単独の改行が出現しました。
		BareCR,

		/// @brief LF 単独の改行が出現しました。
		BareLF,

		/// @brief 行ごとの列数が一致しません。
		InconsistentColumns,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief CSV のパースエラーの種類を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value CSV のパースエラーの種類
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, CSVParseErrorCode value);
}
