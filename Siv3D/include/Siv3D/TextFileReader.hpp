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
# include <memory>
# include "Common.hpp"
# include "Array.hpp"
# include "String.hpp"
# include "TextEncoding.hpp"
# include "IReader.hpp"
# include "Optional.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TextFileReader
	//
	////////////////////////////////////////////////////////////////

	/// @brief 読み込み用テキストファイル
	/// @remark エンコーディングを省略すると BOM から判定し、BOM がなければ UTF-8 として読み込みます。
	/// UTF8_NO_BOM を指定すると BOM も本文として扱います。それ以外を指定すると一致する BOM が必要です。
	/// @remark オープン時の IReader の現在位置から、その時点のサイズまで読み込みます。
	/// 先読みで位置が進むため、読み込み中は外部から操作しないでください。
	/// @remark CR は取り除き、NUL は文字として保持します。デコード時に不正な文字列は U+FFFD に置換します。
	/// UTF-8 入力を std::string に読み込む場合は不正なバイトもそのまま保持します。
	/// @remark 未読のデータがない場合や読み込みが false を返す場合、文字列や配列の出力先は空になります。
	/// IReader が送出した例外は呼び出し元に伝播し、出力先に読みかけの内容が残ることがあります。
	/// @code
	/// TextFileReader reader{ path };
	/// if (not reader) { return false; }
	/// String line;
	/// while (reader.readLine(line)) { Print << line; }
	/// return (not reader.hasError());
	/// @endcode
	class TextFileReader
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		TextFileReader();

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param encoding テキストのエンコーディング形式
		[[nodiscard]]
		explicit TextFileReader(FilePathView path, const Optional<TextEncoding>& encoding = unspecified);

		/// @brief テキストファイルを Reader オブジェクト経由でオープンします。
		/// @param reader 読み込みに使用する Reader オブジェクト
		/// @param encoding テキストのエンコーディング形式
		[[nodiscard]]
		explicit TextFileReader(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding = unspecified);

		/// @brief テキストファイルを Reader オブジェクト経由でオープンします。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader 読み込みに使用する Reader オブジェクト
		/// @param encoding テキストのエンコーディング形式
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit TextFileReader(Reader&& reader, const Optional<TextEncoding>& encoding = unspecified);

		TextFileReader(const TextFileReader& other) = delete;

		/// @brief ムーブコンストラクタ
		/// @param other ムーブする TextFileReader。移動後は閉じた状態になり、再び open() できます。
		TextFileReader(TextFileReader&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		~TextFileReader();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		TextFileReader& operator =(const TextFileReader& other) = delete;

		/// @brief ムーブ代入演算子
		/// @param other ムーブする TextFileReader。移動後は閉じた状態になり、再び open() できます。
		/// @return *this
		TextFileReader& operator =(TextFileReader&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	open
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param encoding テキストのエンコーディング形式
		/// @return オープンに成功した場合 true。BOM の判定失敗や不一致を含む失敗時は閉じた状態になり false
		bool open(FilePathView path, const Optional<TextEncoding>& encoding = unspecified);

		/// @brief テキストファイルを Reader オブジェクト経由でオープンします。
		/// @param reader 読み込みに使用する Reader オブジェクト
		/// @param encoding テキストのエンコーディング形式
		/// @return オープンに成功した場合 true。BOM の判定失敗や不一致を含む失敗時は閉じた状態になり false
		bool open(std::unique_ptr<IReader> reader, const Optional<TextEncoding>& encoding = unspecified);

		/// @brief テキストファイルを Reader オブジェクト経由でオープンします。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader 読み込みに使用する Reader オブジェクト
		/// @param encoding テキストのエンコーディング形式
		/// @return オープンに成功した場合 true。BOM の判定失敗や不一致を含む失敗時は閉じた状態になり false
		template <ReaderObject Reader>
		bool open(Reader&& reader, const Optional<TextEncoding>& encoding = unspecified);

		////////////////////////////////////////////////////////////////
		//
		//	close
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルをクローズします。
		/// @remark 読み込み用バッファは再利用のため保持されます。保持した領域を解放するにはオブジェクトを破棄します。
		void close();

		////////////////////////////////////////////////////////////////
		//
		//	isOpen
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルがオープンされているかを返します。
		/// @return ファイルがオープンされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isOpen() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルがオープンされているかを返します。
		/// @remark `isOpen()` と同じです。
		/// @return ファイルがオープンされている場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEOF
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力の終端に達したかを返します。
		/// @return オープンしていて、先読みした分も含めて未読のデータがなく、読み込みエラーがない場合 true
		[[nodiscard]]
		bool isEOF() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasError
		//
		////////////////////////////////////////////////////////////////

		/// @brief オープン後の読み込みでエラーが発生したかを返します。
		/// @remark 入力の終端より手前で読み込みが止まると、以降は open() し直すまで読み込めません。
		/// 終端への到達や不正な文字の置換はエラーに含みません。close() または open() で状態をリセットします。
		/// @return 読み込みエラーが発生した場合 true
		[[nodiscard]]
		bool hasError() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	readChar
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルから 1 文字読み込みます。
		/// @return 読み込みに成功した場合はその文字の Optional, ファイルの終端や失敗の場合は none
		[[nodiscard]]
		Optional<char32> readChar();

		////////////////////////////////////////////////////////////////
		//
		//	readLine
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルから 1 行読み込みます。
		/// @remark 区切りの LF は含みません。末尾の LF の後に空行は返しません。
		/// @return 読み込みに成功した場合はその文字列の Optional, ファイルの終端や失敗の場合は none
		[[nodiscard]]
		Optional<String> readLine();

		////////////////////////////////////////////////////////////////
		//
		//	readLines
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から終端まですべての行を読み込みます。
		/// @return LF で分割した行の配列。末尾の LF に続く空行も含めます。CR の除去後に空の場合や失敗時は空の配列を返します。
		[[nodiscard]]
		Array<String> readLines();

		////////////////////////////////////////////////////////////////
		//
		//	readAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から終端まで読み込みます。
		/// @return 読み込んだ文字列。終端や失敗の場合は空の文字列
		[[nodiscard]]
		String readAll();

		////////////////////////////////////////////////////////////////
		//
		//	readAllUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から終端まで読み込みます。
		/// @return 読み込んだ文字列。終端や失敗の場合は空の文字列
		[[nodiscard]]
		std::string readAllUTF8();

		////////////////////////////////////////////////////////////////
		//
		//	readChar
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルから 1 文字読み込みます。
		/// @param ch 読み込んだ文字の格納先。読み込めなかった場合は `U'\0'`
		/// @return 読み込みに成功した場合 true, ファイルの終端や失敗の場合は false
		bool readChar(char32& ch);

		////////////////////////////////////////////////////////////////
		//
		//	readLine
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルから 1 行読み込みます。
		/// @param line 区切りの LF を含まない文字列の格納先
		/// @remark 同じ line を繰り返し渡すと、文字列の領域を再利用できます。
		/// @return 読み込みに成功した場合 true, ファイルの終端や失敗の場合は false
		bool readLine(std::string& line);

		/// @brief テキストファイルから 1 行読み込みます。
		/// @param line 区切りの LF を含まない文字列の格納先
		/// @remark 同じ line を繰り返し渡すと、文字列の領域を再利用できます。
		/// @return 読み込みに成功した場合 true, ファイルの終端や失敗の場合は false
		bool readLine(String& line);

		////////////////////////////////////////////////////////////////
		//
		//	readLines
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から終端まですべての行を読み込みます。
		/// @param lines LF で分割した行の格納先。末尾の LF に続く空行も含めます。
		/// @return 未読のデータを最後まで読み込んだ場合 true。読み込み前にすでに終端だった場合や失敗時は false
		bool readLines(Array<std::string>& lines);

		/// @brief 現在位置から終端まですべての行を読み込みます。
		/// @param lines LF で分割した行の格納先。末尾の LF に続く空行も含めます。
		/// @return 未読のデータを最後まで読み込んだ場合 true。読み込み前にすでに終端だった場合や失敗時は false
		bool readLines(Array<String>& lines);

		////////////////////////////////////////////////////////////////
		//
		//	readAll
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から終端まで読み込みます。
		/// @param s 読み込んだ文字列の格納先
		/// @return 未読のデータを最後まで読み込んだ場合 true。読み込み前にすでに終端だった場合や失敗時は false
		bool readAll(std::string& s);

		/// @brief 現在位置から終端まで読み込みます。
		/// @param s 読み込んだ文字列の格納先
		/// @return 未読のデータを最後まで読み込んだ場合 true。読み込み前にすでに終端だった場合や失敗時は false
		bool readAll(String& s);

		////////////////////////////////////////////////////////////////
		//
		//	encoding
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストのエンコーディング形式を返します。
		/// @return テキストのエンコーディング形式。未オープンの場合は `TextEncoding::UTF8_NO_BOM`
		[[nodiscard]]
		TextEncoding encoding() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	path
		//
		////////////////////////////////////////////////////////////////

		/// @brief オープンしているファイルのフルパスを返します。
		/// @return パスを指定してオープンした場合はファイルのフルパス。それ以外の場合は空の文字列。
		[[nodiscard]]
		const FilePath& path() const noexcept;

	private:

		class TextFileReaderDetail;

		std::unique_ptr<TextFileReaderDetail> pImpl;
	};
}

# include "detail/TextFileReader.ipp"
