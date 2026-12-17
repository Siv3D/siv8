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
# include "XMLAttribute.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	XMLElement
	//
	////////////////////////////////////////////////////////////////

	/// @brief XML 要素への読み取り専用の参照。元の文書を共有し、XML::Load(path).root() の結果も保持できます。
	/// @remark 名前は接頭辞と大文字・小文字を含めて比較します。検索は直下の項目を順に調べます。
	/// 同じ要素の値を繰り返し使う場合は取得した要素や変換後の値を保持すると再検索を省けます。
	/// @remark 無効な要素の子や属性を検索すると無効な参照、走査には空の範囲を返します。at() は例外を送出します。
	/// @code
	/// const int32 width = root[U"Window"].attribute(U"width").getOr<int32>(800);
	/// for (const auto enemy : root.children(U"Enemy"))
	/// {
	///     Print << enemy.attribute(U"id").get<String>();
	/// }
	/// @endcode
	class XMLElement
	{
	public:

		/// @brief 無効な要素を作成します。
		[[nodiscard]]
		XMLElement() = default;

		/// @brief 要素が存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 無効な要素かを返します。
		[[nodiscard]]
		bool isInvalid() const noexcept;

		/// @brief isValid() の結果を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 要素名を返します。無効な要素では空文字列です。
		[[nodiscard]]
		String name() const;

		/// @brief 直下のテキストと CDATA を順に連結します。無効な要素では空文字列です。
		/// @remark `<p>A<b>B</b>C</p>` の p では U"AC" を返します。
		[[nodiscard]]
		String text() const;

		/// @brief 子孫も含めてテキストと CDATA を文書順に連結します。無効な要素では空文字列です。
		/// @remark `<p>A<b>B</b>C</p>` の p では U"ABC" を返します。
		[[nodiscard]]
		String textContent() const;

		/// @brief 直下にある同名の最初の子要素を返します。存在しない場合は無効な要素です。
		/// @param name 要素名
		[[nodiscard]]
		XMLElement operator [](StringView name) const;

		/// @brief 要素名を UTF-8 で指定するオーバーロードです。
		/// @see operator [](StringView)
		[[nodiscard]]
		XMLElement operator [](std::string_view name) const noexcept;

		/// @brief operator [] と同じ子要素を返します。
		/// @param name 要素名
		[[nodiscard]]
		XMLElement child(StringView name) const;

		/// @brief 要素名を UTF-8 で指定するオーバーロードです。
		/// @see child(StringView)
		[[nodiscard]]
		XMLElement child(std::string_view name) const noexcept;

		/// @brief 直下にある同名の最初の子要素を返します。
		/// @throw Error 子要素が見つからない場合
		/// @param name 要素名
		[[nodiscard]]
		XMLElement at(StringView name) const;

		/// @brief 要素名を UTF-8 で指定するオーバーロードです。
		/// @see at(StringView)
		[[nodiscard]]
		XMLElement at(std::string_view name) const;

		/// @brief 親要素を返します。ルート要素の場合など、親要素がない場合は無効な要素です。
		[[nodiscard]]
		XMLElement parent() const noexcept;

		/// @brief 直下の最初の子要素を返します。子要素がない場合は無効な要素です。
		[[nodiscard]]
		XMLElement firstChild() const noexcept;

		/// @brief 同じ親を持つ次の要素を返します。存在しない場合は無効な要素です。
		[[nodiscard]]
		XMLElement nextSibling() const noexcept;

		/// @brief 直下の全ての子要素を文書順に走査します。
		[[nodiscard]]
		XMLView<XMLElement> children() const noexcept;

		/// @brief 指定した名前の直下の子要素を文書順に走査します。該当しない場合は空の範囲です。
		/// @param name 要素名
		[[nodiscard]]
		XMLView<XMLElement> children(StringView name) const;

		/// @brief 要素名を UTF-8 で指定するオーバーロードです。
		/// @see children(StringView)
		[[nodiscard]]
		XMLView<XMLElement> children(std::string_view name) const noexcept;

		/// @brief 直下のテキストやコメントなども含め、全ノードを文書順に走査します。
		[[nodiscard]]
		XMLView<XMLNode> nodes() const noexcept;

		/// @brief 指定した属性を返します。存在しない場合は無効な属性です。
		/// @param name 属性名
		[[nodiscard]]
		XMLAttribute attribute(StringView name) const;

		/// @brief 属性名を UTF-8 で指定するオーバーロードです。
		/// @see attribute(StringView)
		[[nodiscard]]
		XMLAttribute attribute(std::string_view name) const noexcept;

		/// @brief 属性を入力順に走査します。
		[[nodiscard]]
		XMLView<XMLAttribute> attributes() const noexcept;

		/// @brief 子要素を持たない要素の text() を指定した型に変換します。
		/// @return 変換した値。無効な要素、子要素がある場合、変換失敗時は none
		/// @remark `<title/>` の getOpt<String>() は空文字列を保持します。
		/// @see @ref xml_value_conversion "文字列の型変換"
		template <class Type>
		[[nodiscard]]
		Optional<Type> getOpt() const;

		/// @brief 要素の値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @throw Error 要素の値が存在しないか、変換できない場合
		/// @see getOpt()
		template <class Type>
		[[nodiscard]]
		Type get() const;

		/// @brief 要素の値が存在し、変換できる場合はその値を返します。
		/// @param defaultValue 欠落または変換失敗時に返す値
		/// @see getOpt()
		template <class Type, class U>
		[[nodiscard]]
		Type getOr(U&& defaultValue) const;

	private:

		friend class XML;
		friend class XMLNode;
		friend class detail::XMLIterator<XMLElement>;

		XMLElement(std::shared_ptr<const detail::XMLDocument> doc, uint32 index) noexcept;

		[[nodiscard]]
		Optional<std::string_view> simpleText(std::string& buffer) const;

		std::shared_ptr<const detail::XMLDocument> m_document;
		uint32 m_index = 0;
	};
}

# include "detail/XMLElement.ipp"
