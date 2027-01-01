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

namespace s3d
{
	template <class Type>
	XMLView<Type>::XMLView(std::shared_ptr<const detail::XMLDocument> doc, const uint32 first, const uint32 param) noexcept
		: m_document{ std::move(doc) }
		, m_first{ first }
		, m_param{ param } {}

	template <class Type>
	typename XMLView<Type>::iterator XMLView<Type>::begin() const noexcept
	{
		return{ m_document, (m_document ? m_first : 0), m_param };
	}

	template <class Type>
	typename XMLView<Type>::iterator XMLView<Type>::end() const noexcept
	{
		return{ m_document, 0, m_param };
	}

	template <class Type>
	bool XMLView<Type>::isEmpty() const noexcept
	{
		return (not m_document) || (m_first == 0);
	}

	inline XMLNode::XMLNode(std::shared_ptr<const detail::XMLDocument> doc, const uint32 index) noexcept
		: m_document{ std::move(doc) }
		, m_index{ index } {}

	inline XMLNode::operator bool() const noexcept
	{
		return (m_document && m_index);
	}
}
