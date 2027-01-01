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
	namespace detail
	{
		[[noreturn]]
		void ThrowXMLGetError(const char* source, const char* type, StringView name);

		template <class Float>
		[[nodiscard]]
		Optional<Float> ParseXMLFloat(std::string_view text) noexcept;

		template <class Type>
		[[nodiscard]]
		Optional<Type> ParseXMLValue(const std::string_view text)
		{
			if constexpr (std::same_as<Type, String>)
			{
				return Unicode::FromUTF8(text);
			}
			else if constexpr (std::same_as<Type, std::string>)
			{
				return std::string{ text };
			}
			else if constexpr (std::same_as<Type, bool>)
			{
				return ParseBoolOpt(text);
			}
			else if constexpr (std::integral<Type>)
			{
				// ParseInt supports the fixed-width types. Also accept long, size_t, etc.
				using Wide = std::conditional_t<std::is_signed_v<Type>, int64, uint64>;
				const auto value = ParseIntOpt<Wide>(text);
				if (not value || (*value < std::numeric_limits<Type>::lowest()) || (std::numeric_limits<Type>::max() < *value))
				{
					return none;
				}

				return static_cast<Type>(*value);
			}
			else if constexpr (std::same_as<Type, float> || std::same_as<Type, double>)
			{
				return ParseXMLFloat<Type>(text);
			}
			else
			{
				std::istringstream input{ std::string{ text } };
				Type value{};
				if (not (input >> value))
				{
					return none;
				}

				input >> std::ws;
				if (not input.eof())
				{
					return none;
				}

				return value;
			}
		}
	}

	inline XMLAttribute::XMLAttribute(std::shared_ptr<const detail::XMLDocument> doc, const uint32 index) noexcept
		: m_document{ std::move(doc) }
		, m_index{ index } {}

	inline bool XMLAttribute::isValid() const noexcept
	{
		return (m_document && m_index);
	}

	inline bool XMLAttribute::isInvalid() const noexcept
	{
		return (not isValid());
	}

	inline XMLAttribute::operator bool() const noexcept
	{
		return isValid();
	}

	template <class Type>
	Optional<Type> XMLAttribute::getOpt() const
	{
		if (not isValid())
		{
			return none;
		}

		return detail::ParseXMLValue<Type>(valueUTF8());
	}

	template <class Type>
	Type XMLAttribute::get() const
	{
		if (auto value = getOpt<Type>())
		{
			return std::move(*value);
		}

		detail::ThrowXMLGetError("XMLAttribute", typeid(Type).name(), name());
	}

	template <class Type, class U>
	Type XMLAttribute::getOr(U&& defaultValue) const
	{
		return getOpt<Type>().value_or(std::forward<U>(defaultValue));
	}
}
