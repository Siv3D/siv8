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
# include "StringView.hpp"

namespace s3d
{
	struct FormatData;
	class IReader;

	////////////////////////////////////////////////////////////////
	//
	//	TextEncoding
	//
	////////////////////////////////////////////////////////////////

	/// @brief テキストファイルのエンコーディング形式
	enum class TextEncoding : uint8
	{
		/// @brief BOM なしの UTF-8
		UTF8_NO_BOM,

		/// @brief BOM 付きの UTF-8
		UTF8_WITH_BOM,

		/// @brief BOM 付きの UTF-16LE
		UTF16LE,

		/// @brief BOM 付きの UTF-16BE
		UTF16BE,

		/// @brief BOM なしの UTF-8。TextFileWriter の引数の既定値は UTF8_WITH_BOM です。
		Default = UTF8_NO_BOM,
	};

	////////////////////////////////////////////////////////////////
	//
	//	Byte Order Mark (BOM)
	//
	////////////////////////////////////////////////////////////////

	/// @brief UTF-8 の BOM
	inline constexpr uint8 BOM_UTF8[3] = { 0xEF, 0xBB, 0xBF };

	/// @brief UTF-16LE の BOM
	inline constexpr uint8 BOM_UTF16LE[2] = { 0xFF, 0xFE };

	/// @brief UTF-16BE の BOM
	inline constexpr uint8 BOM_UTF16BE[2] = { 0xFE, 0xFF };

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	/// @brief テキストファイルのエンコーディング形式を文字列に変換します。
	/// @param formatData 文字列バッファ
	/// @param value テキストファイルのエンコーディング形式
	/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
	void Formatter(FormatData& formatData, TextEncoding value);

	namespace Unicode
	{
		////////////////////////////////////////////////////////////////
		//
		//	GetTextEncoding
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の読み込み位置から BOM を判定します。読み込み位置は変わりません。
		/// @param reader 読み込み元
		/// @param encoding 判定結果の格納先。BOM がない場合は UTF8_NO_BOM。失敗時は変更しません。
		/// @return 判定できた場合 true, 未オープンまたは先読み失敗などの場合は false
		[[nodiscard]]
		bool GetTextEncoding(const IReader& reader, TextEncoding& encoding);

		/// @brief 現在の読み込み位置から BOM を判定します。読み込み位置は変わりません。
		/// @param reader 読み込み元
		/// @return 判定した形式。BOM がない場合や判定失敗時は UTF8_NO_BOM
		[[nodiscard]]
		TextEncoding GetTextEncoding(const IReader& reader);

		/// @brief ファイルの先頭の BOM を判定します。
		/// @param path ファイルパス
		/// @return 判定した形式。BOM がない場合や判定失敗時は UTF8_NO_BOM
		[[nodiscard]]
		TextEncoding GetTextEncoding(FilePathView path);

		////////////////////////////////////////////////////////////////
		//
		//	GetBOMSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルの BOM のサイズ（バイト）を返します。
		/// @param encoding エンコーディング形式
		/// @return テキストファイルの BOM のサイズ（バイト）
		[[nodiscard]]
		constexpr int32 GetBOMSize(TextEncoding encoding) noexcept;
	}
}

# include "detail/TextEncoding.ipp"
