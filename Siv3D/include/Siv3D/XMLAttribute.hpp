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
# include <limits>
# include <sstream>
# include "ParseBool.hpp"
# include "ParseInt.hpp"
# include "Unicode.hpp"
# include "XMLNode.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	XMLAttribute
	//
	////////////////////////////////////////////////////////////////

	/// @brief XML 属性への読み取り専用の参照。コピーすると元の文書を共有します。
	class XMLAttribute
	{
	public:

		/// @brief 無効な属性を作成します。
		[[nodiscard]]
		XMLAttribute() = default;

		/// @brief 属性が存在するかを返します。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 無効な属性かを返します。
		[[nodiscard]]
		bool isInvalid() const noexcept;

		/// @brief isValid() の結果を返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 属性名を返します。無効な属性では空文字列です。
		[[nodiscard]]
		String name() const;

		/// @brief 属性値を返します。空の属性値と欠落を区別するには getOpt<String>() を使います。
		[[nodiscard]]
		String value() const;

		/// @brief 属性値を指定した型に変換します。
		/// @return 変換した値。属性が存在しないか変換できない場合は none
		/// @anchor xml_value_conversion
		/// @remark String は空白を含めた文字列、std::string はその UTF-8 表現を返します。空文字列も有効です。
		/// 整数は 10 進数、bool は大文字・小文字を区別せず true または false を受け付けます。
		/// 数値、bool、ストリーム入力で変換する型は、値の後ろに空白以外の文字が残ると失敗します。
		template <class Type>
		[[nodiscard]]
		Optional<Type> getOpt() const;

		/// @brief 属性値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @throw Error 属性値が存在しないか、変換できない場合
		/// @see getOpt()
		template <class Type>
		[[nodiscard]]
		Type get() const;

		/// @brief 属性値が存在し、変換できる場合はその値を返します。
		/// @param defaultValue 欠落または変換失敗時に返す値
		/// @see getOpt()
		template <class Type, class U>
		[[nodiscard]]
		Type getOr(U&& defaultValue) const;

	private:

		friend class XMLElement;
		friend class detail::XMLIterator<XMLAttribute>;

		XMLAttribute(std::shared_ptr<const detail::XMLDocument> doc, uint32 index) noexcept;

		[[nodiscard]]
		std::string_view valueUTF8() const noexcept;

		std::shared_ptr<const detail::XMLDocument> m_document;
		uint32 m_index = 0;
	};
}

# include "detail/XMLAttribute.ipp"
