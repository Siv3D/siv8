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
# include "Array.hpp"
# include "IReader.hpp"
# include "Result.hpp"
# include "XMLElement.hpp"
# include "XMLParseErrorReason.hpp"
# include "XMLReadOptions.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	XML
	//
	////////////////////////////////////////////////////////////////

	/// @brief 読み取り専用の XML 文書。コピーや要素の参照は文書全体を共有します。
	/// @remark UTF-8（BOM は任意）と BOM 付き UTF-16 に対応します。XML 宣言の encoding は入力と一致する必要があります。
	/// DOCTYPE は受け付けません。要素名・属性名は名前空間の接頭辞を含む名前で扱います。
	/// @remark Parse() と Load() は失敗時に無効な文書を返します。原因や位置を調べるには ParseResult() と LoadResult() を使います。
	/// @code
	/// const XML xml = XML::Load(U"stage.xml");
	/// for (const auto enemy : xml.root().children(U"Enemy"))
	/// {
	///     const int32 hp = enemy.attribute(U"hp").getOr<int32>(100);
	/// }
	/// @endcode
	class XML
	{
	public:

		/// @brief 無効な文書を作成します。
		[[nodiscard]]
		XML() = default;

		/// @brief 文書が存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 無効な文書かを返します。
		[[nodiscard]]
		bool isInvalid() const noexcept;

		/// @brief isValid() の結果を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief ルート要素を返します。無効な文書では無効な要素です。
		[[nodiscard]]
		XMLElement root() const noexcept;

		/// @brief ルート要素とその前後のコメント、処理命令を文書順に走査します。XML 宣言は含みません。
		[[nodiscard]]
		XMLView<XMLNode> nodes() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief XML 文書を文字列に変換します。無効な文書では空文字列を返します。
		/// @remark 要素内の空白と混在するテキストの順序を保ちます。引用符や実体参照の表記は変わることがあります。
		/// XML 宣言に文字コードを出力する場合は UTF-8 です。
		[[nodiscard]]
		String format() const;

		/// @brief format() の結果を UTF-8（BOM なし）で返します。
		[[nodiscard]]
		std::string formatUTF8() const;

		/// @brief XML 文書を UTF-8（BOM なし）で保存します。
		/// @param path 保存先のファイルパス
		/// @return 保存に成功した場合 true, 無効な文書または保存に失敗した場合 false
		[[nodiscard]]
		bool save(FilePathView path) const;

		////////////////////////////////////////////////////////////////
		//
		//	Parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief XML のバイト列を解析します。
		/// @param content XML のバイト列
		/// @param options 読み込み上限
		/// @param pathHint 診断に使う入力名
		[[nodiscard]]
		static XML Parse(std::string_view content, const XMLReadOptions& options = {}, FilePathView pathHint = U"");

		/// @brief XML の文字列を UTF-8 に変換して解析します。
		/// @see Parse(std::string_view, const XMLReadOptions&, FilePathView)
		[[nodiscard]]
		static XML Parse(StringView content, const XMLReadOptions& options = {}, FilePathView pathHint = U"");

		/// @brief XML のバイト列を解析し、成功時は文書、失敗時は最初のエラーを含む配列を返します。
		/// @see Parse()
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> ParseResult(std::string_view content, const XMLReadOptions& options = {}, FilePathView pathHint = U"");

		/// @brief XML の文字列を UTF-8 に変換して解析し、失敗時は診断を返します。
		/// @see ParseResult(std::string_view, const XMLReadOptions&, FilePathView)
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> ParseResult(StringView content, const XMLReadOptions& options = {}, FilePathView pathHint = U"");

		////////////////////////////////////////////////////////////////
		//
		//	Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルから XML 文書を読み込みます。
		/// @param path ファイルパス
		/// @param options 読み込み上限
		[[nodiscard]]
		static XML Load(FilePathView path, const XMLReadOptions& options = {});

		/// @brief リーダーの現在位置から末尾まで XML 文書を読み込みます。失敗時も読み取り位置が進むことがあります。
		/// @param reader 読み込み元
		/// @param options 読み込み上限
		[[nodiscard]]
		static XML Load(IReader& reader, const XMLReadOptions& options = {});

		/// @brief リーダーの所有権を受け取って読み込みます。
		/// @see Load(IReader&, const XMLReadOptions&)
		[[nodiscard]]
		static XML Load(std::unique_ptr<IReader> reader, const XMLReadOptions& options = {});

		/// @brief 一時リーダーから読み込みます。
		/// @see Load(IReader&, const XMLReadOptions&)
		template <ReaderObject Reader>
		[[nodiscard]]
		static XML Load(Reader&& reader, const XMLReadOptions& options = {});

		/// @brief ファイルから読み込み、成功時は文書、失敗時は最初のエラーを含む配列を返します。
		/// @see Load(FilePathView, const XMLReadOptions&)
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> LoadResult(FilePathView path, const XMLReadOptions& options = {});

		/// @brief リーダーから読み込み、失敗時は診断を返します。
		/// @see Load(IReader&, const XMLReadOptions&)
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> LoadResult(IReader& reader, const XMLReadOptions& options = {});

		/// @brief リーダーの所有権を受け取って読み込み、失敗時は診断を返します。
		/// @see Load(IReader&, const XMLReadOptions&)
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> LoadResult(std::unique_ptr<IReader> reader, const XMLReadOptions& options = {});

		/// @brief 一時リーダーから読み込み、失敗時は診断を返します。
		/// @see Load(IReader&, const XMLReadOptions&)
		template <ReaderObject Reader>
		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> LoadResult(Reader&& reader, const XMLReadOptions& options = {});

		friend void Formatter(FormatData& formatData, const XML& xml);

	private:

		[[nodiscard]]
		static Result<XML, Array<XMLParseErrorReason>> FromResult(Result<std::shared_ptr<detail::XMLDocument>, XMLParseErrorReason>&& result);

		std::shared_ptr<const detail::XMLDocument> m_document;
	};
}

# include "detail/XML.ipp"
