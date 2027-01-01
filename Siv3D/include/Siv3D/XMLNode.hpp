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
# include <ranges>
# include "String.hpp"
# include "XMLNodeType.hpp"

namespace s3d
{
	class XML;
	class XMLElement;
	class XMLAttribute;

	namespace detail
	{
		struct XMLDocument;

		[[nodiscard]]
		uint32 NextXMLNode(const XMLDocument& doc, uint32 index) noexcept;

		[[nodiscard]]
		uint32 NextXMLElement(const XMLDocument& doc, uint32 index, uint32 filter) noexcept;

		template <class Type>
		class XMLIterator
		{
		public:

			using value_type = Type;
			using difference_type = std::ptrdiff_t;
			using iterator_concept = std::forward_iterator_tag;
			using iterator_category = std::input_iterator_tag;

			XMLIterator() = default;

			XMLIterator(std::shared_ptr<const XMLDocument> doc, const uint32 index, const uint32 param) noexcept
				: m_document{ std::move(doc) }
				, m_index{ index }
				, m_param{ param } {}

			[[nodiscard]]
			Type operator *() const noexcept
			{
				return Type{ m_document, m_index };
			}

			XMLIterator& operator ++() noexcept
			{
				if constexpr (std::same_as<Type, XMLAttribute>)
				{
					if (++m_index == m_param)
					{
						m_index = 0;
					}
				}
				else if constexpr (std::same_as<Type, XMLElement>)
				{
					m_index = NextXMLElement(*m_document, m_index, m_param);
				}
				else
				{
					m_index = NextXMLNode(*m_document, m_index);
				}

				return *this;
			}

			XMLIterator operator ++(int) noexcept
			{
				const auto previous = *this;
				++(*this);
				return previous;
			}

			friend bool operator ==(const XMLIterator&, const XMLIterator&) noexcept = default;

		private:

			std::shared_ptr<const XMLDocument> m_document;
			uint32 m_index = 0;
			uint32 m_param = 0; // End of attribute range, or first element with the selected name.
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	XMLView
	//
	////////////////////////////////////////////////////////////////

	/// @brief 文書を共有し、要素・属性・ノードを順番に走査するビュー
	/// @remark ビュー、イテレータ、取り出した各項目は元の XML の破棄後も使用できます。
	template <class Type>
	class XMLView : public std::ranges::view_interface<XMLView<Type>>
	{
	public:

		using iterator = detail::XMLIterator<Type>;

		/// @brief 先頭を指すイテレータを返します。
		[[nodiscard]]
		iterator begin() const noexcept;

		/// @brief 終端を指すイテレータを返します。
		[[nodiscard]]
		iterator end() const noexcept;

		/// @brief 走査対象がないかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

	private:

		friend class XML;
		friend class XMLElement;

		XMLView(std::shared_ptr<const detail::XMLDocument> doc, uint32 first, uint32 param = 0) noexcept;

		std::shared_ptr<const detail::XMLDocument> m_document;
		uint32 m_first;
		uint32 m_param;
	};

	////////////////////////////////////////////////////////////////
	//
	//	XMLNode
	//
	////////////////////////////////////////////////////////////////

	/// @brief XML の要素、テキスト、CDATA、コメントまたは処理命令への読み取り専用の参照
	/// @remark 要素とテキストが混在する場合、XMLElement::nodes() で順序を保って取得できます。
	class XMLNode
	{
	public:

		/// @brief 無効なノードを作成します。
		[[nodiscard]]
		XMLNode() = default;

		/// @brief ノードの種類を返します。
		[[nodiscard]]
		XMLNodeType type() const noexcept;

		/// @brief 有効なノードかを返します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 要素名または処理命令のターゲットを返します。それ以外は空文字列です。
		[[nodiscard]]
		String name() const;

		/// @brief テキスト、CDATA、コメント、処理命令の内容を返します。要素または無効なノードでは空文字列です。
		[[nodiscard]]
		String value() const;

		/// @brief このノードを要素として返します。要素以外では無効な要素を返します。
		[[nodiscard]]
		XMLElement asElement() const noexcept;

		/// @brief 親要素を返します。存在しない場合は無効な要素を返します。
		[[nodiscard]]
		XMLElement parent() const noexcept;

	private:

		friend class detail::XMLIterator<XMLNode>;

		XMLNode(std::shared_ptr<const detail::XMLDocument> doc, uint32 index) noexcept;

		std::shared_ptr<const detail::XMLDocument> m_document;
		uint32 m_index = 0;
	};
}

template <class Type>
inline constexpr bool std::ranges::enable_borrowed_range<s3d::XMLView<Type>> = true;

# include "detail/XMLNode.ipp"
