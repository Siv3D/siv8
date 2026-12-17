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
	inline XMLElement::XMLElement(std::shared_ptr<const detail::XMLDocument> doc, const uint32 index) noexcept
		: m_document{ std::move(doc) }
		, m_index{ index } {}

	inline bool XMLElement::isValid() const noexcept
	{
		return (m_document && m_index);
	}

	inline bool XMLElement::isInvalid() const noexcept
	{
		return (not isValid());
	}

	inline XMLElement::operator bool() const noexcept
	{
		return isValid();
	}

	inline XMLElement XMLElement::operator [](const StringView name) const
	{
		return child(name);
	}

	inline XMLElement XMLElement::operator [](const std::string_view name) const noexcept
	{
		return child(name);
	}

	template <class Type>
	Optional<Type> XMLElement::getOpt() const
	{
		std::string buffer;
		if (const auto text = simpleText(buffer))
		{
			return detail::ParseXMLValue<Type>(*text);
		}

		return none;
	}

	template <class Type>
	Type XMLElement::get() const
	{
		if (auto value = getOpt<Type>())
		{
			return std::move(*value);
		}

		detail::ThrowXMLGetError("XMLElement", typeid(Type).name(), name());
	}

	template <class Type, class U>
	Type XMLElement::getOr(U&& defaultValue) const
	{
		return getOpt<Type>().value_or(std::forward<U>(defaultValue));
	}
}
