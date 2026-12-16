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
# include "String.hpp"
# include "TextEncoding.hpp"
# include "FileWriteMode.hpp"
# include "Format.hpp"

namespace s3d
{
	class TextFileWriter;

	namespace detail
	{
		/// @brief テキストファイル書き込みバッファ
		class TextFileWriterBuffer
		{
		public:

			explicit TextFileWriterBuffer(TextFileWriter& writer) noexcept;

			TextFileWriterBuffer(TextFileWriterBuffer&& other) noexcept;

			~TextFileWriterBuffer();

			/// @brief テキストファイル書き込みバッファにデータを書き込みます。
			/// @param value 書き込むデータ
			/// @return *this
			TextFileWriterBuffer& operator <<(const Concept::Formattable auto& value) SIV3D_LIFETIMEBOUND;

		private:

			FormatData m_formatData;

			TextFileWriter* m_writer;
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	TextFileWriter
	//
	////////////////////////////////////////////////////////////////

	/// @brief 書き込み用テキストファイル
	/// @details CR を取り除き、LF を CRLF に変換します。書き込みはバッファリングされます。
	/// UTF-32 入力の不正な値は U+FFFD に置換します。
	/// オープンの成否は isOpen() で、保存の成否は最後に close() で確認できます。
	/// ムーブ元は未オープンの状態になり、再び open() できます。
	/// @code
	/// TextFileWriter writer{ path, TextEncoding::UTF8_NO_BOM };
	/// if (not writer) { return false; }
	/// writer.writeln(U"Score: ", score);
	/// return writer.close();
	/// @endcode
	class TextFileWriter
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		TextFileWriter();

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param encoding テキストのエンコーディング形式
		/// @see open()
		[[nodiscard]]
		TextFileWriter(FilePathView path, TextEncoding encoding);

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param writeMode ファイルの書き込みモード
		/// @param encoding テキストのエンコーディング形式
		/// @see open()
		[[nodiscard]]
		explicit TextFileWriter(FilePathView path, FileWriteMode writeMode = FileWriteMode::Trunc, TextEncoding encoding = TextEncoding::UTF8_WITH_BOM);

		TextFileWriter(const TextFileWriter& other) = delete;

		/// @brief ムーブコンストラクタ
		/// @param other ムーブする TextFileWriter
		TextFileWriter(TextFileWriter&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		~TextFileWriter();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		TextFileWriter& operator =(const TextFileWriter& other) = delete;

		/// @brief ムーブ代入演算子
		/// @param other ムーブする TextFileWriter
		/// @return *this
		TextFileWriter& operator =(TextFileWriter&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	open
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param encoding テキストのエンコーディング形式
		/// @return ファイルのオープンに成功した場合 true, それ以外の場合は false
		/// @remark FileWriteMode::Trunc で開きます。
		bool open(FilePathView path, TextEncoding encoding);

		/// @brief テキストファイルをオープンします。
		/// @param path ファイルパス
		/// @param writeMode Trunc は既存の内容を消去し、Append は末尾に追記します。
		/// @param encoding 新規作成時、内容消去時、空ファイルへの追記時の形式。既定は BOM 付きの UTF-8 です。
		/// @return オープンに成功した場合 true, 追記先の BOM 判定やオープンに失敗した場合は false
		/// @remark 内容のあるファイルへの追記では既存の BOM に従い、BOM がない場合は UTF-8 とします。
		/// UTF-16 でバイト数が奇数のファイルには追記できません。
		/// @remark path() も指定できます。以前のファイルの保存結果が必要な場合は先に close() を呼んでください。
		bool open(FilePathView path, FileWriteMode writeMode = FileWriteMode::Trunc, TextEncoding encoding = TextEncoding::UTF8_WITH_BOM);

		////////////////////////////////////////////////////////////////
		//
		//	close
		//
		////////////////////////////////////////////////////////////////

		/// @brief バッファの内容を出力し、エラーの有無にかかわらずファイルを閉じます。
		/// @return 出力・クローズのエラーがない場合 true, それ以外の場合は false。未オープンでエラーがない場合も true
		/// @remark 繰り返し呼び出しても同じ結果を返します。
		bool close();

		////////////////////////////////////////////////////////////////
		//
		//	flush
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルを開いたまま書き込みバッファの内容を OS に引き渡します。
		/// @return 出力・クローズのエラーがない場合 true, それ以外の場合は false。未オープンでエラーがない場合も true
		bool flush();

		////////////////////////////////////////////////////////////////
		//
		//	hasError
		//
		////////////////////////////////////////////////////////////////

		/// @brief 出力・クローズのエラーを検出したかを返します。バッファはフラッシュしません。
		/// @return エラーを検出した場合 true, それ以外の場合は false
		/// @remark エラーは次の open() が成功するまで保持されます。オープンの成否は isOpen() で確認します。
		[[nodiscard]]
		bool hasError() const noexcept;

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
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 開いているファイルの内容を消去し、必要な BOM を書き直します。
		/// @return 成功した場合 true, 未オープンまたは出力エラーの場合は false
		bool clear();

		////////////////////////////////////////////////////////////////
		//
		//	write
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルに文字を書き込みます。
		/// @param ch 書き込む文字
		bool write(char ch) = delete;

		/// @brief ファイルに文字を書き込みます。
		/// @param ch 書き込む文字
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool write(char32 ch);

		/// @brief ファイルに文字列を書き込みます。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool write(const char32* s);

		/// @brief ファイルに文字列を書き込みます。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool write(StringView s);

		/// @brief ファイルに文字列を書き込みます。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool write(const String& s);

		/// @brief データを文字列に変換してファイルに書き込みます。
		/// @param args 書き込むデータ
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool write(const Concept::Formattable auto& ... args);

		////////////////////////////////////////////////////////////////
		//
		//	writeln
		//
		////////////////////////////////////////////////////////////////

		bool writeln(char ch) = delete;

		/// @brief ファイルに文字を書き込み、改行します。
		/// @param ch 書き込む文字
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeln(char32 ch);

		/// @brief ファイルに文字列を書き込み、改行します。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeln(const char32* s);

		/// @brief ファイルに文字列を書き込み、改行します。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeln(StringView s);

		/// @brief ファイルに文字列を書き込み、改行します。
		/// @param s 書き込む文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeln(const String& s);

		/// @brief データを文字列に変換してファイルに書き込み、改行します。
		/// @param args 書き込むデータ
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeln(const Concept::Formattable auto& ... args);

		////////////////////////////////////////////////////////////////
		//
		//	writeUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルに UTF-8 文字列を書き込みます。
		/// @remark 入力が UTF-8 です。出力先が UTF-8 のときは改行以外のバイト列を保持し、UTF-16 のときは不正な入力を U+FFFD に置換します。
		/// @param s UTF-8 文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writeUTF8(std::string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	writelnUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief writeUTF8() と同じ方法で書き込み、改行します。
		/// @param s UTF-8 文字列
		/// @return 書き込みを受け付けた場合 true, 未オープンまたは出力エラーの場合は false
		bool writelnUTF8(std::string_view s);

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief データを文字列に変換してファイルに書き込み、一連の `<<` が終わったあとに改行します。
		/// @param value 書き込むデータ
		/// @return 続いて `<<` できるオブジェクト。破棄時に 1 行を書き込むため、戻り値は保持せず同じ式で使い切ってください。
		detail::TextFileWriterBuffer operator <<(const Concept::Formattable auto& value) SIV3D_LIFETIMEBOUND;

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
		/// @return ファイルがオープンしている場合、ファイルのフルパス。それ以外の場合は空の文字列。
		[[nodiscard]]
		const FilePath& path() const noexcept;

	private:

		class TextFileWriterDetail;

		std::unique_ptr<TextFileWriterDetail> pImpl;
	};
}

# include "detail/TextFileWriter.ipp"
