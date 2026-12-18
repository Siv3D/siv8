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

# include <Siv3D/HTTPResponse.hpp>
# include <Siv3D/Char.hpp>
# include <algorithm>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr StringView ToString(const HTTPErrorCode code) noexcept
		{
			using enum HTTPErrorCode;

			switch (code)
			{
			case InvalidRequest: return U"InvalidRequest"_sv;
			case InvalidURL: return U"InvalidURL"_sv;
			case InvalidHeader: return U"InvalidHeader"_sv;
			case InvalidBody: return U"InvalidBody"_sv;
			case QueueFull: return U"QueueFull"_sv;
			case InitializationFailed: return U"InitializationFailed"_sv;
			case DNSFailed: return U"DNSFailed"_sv;
			case ConnectionFailed: return U"ConnectionFailed"_sv;
			case TLSFailed: return U"TLSFailed"_sv;
			case Timeout: return U"Timeout"_sv;
			case Canceled: return U"Canceled"_sv;
			case ProtocolError: return U"ProtocolError"_sv;
			case TransferFailed: return U"TransferFailed"_sv;
			case TooLarge: return U"TooLarge"_sv;
			case UnsupportedEncoding: return U"UnsupportedEncoding"_sv;
			case OutputFailed: return U"OutputFailed"_sv;
			}

			return U"Unknown"_sv;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	HTTPHeaders
	//
	////////////////////////////////////////////////////////////////

	Optional<std::string_view> HTTPHeaders::first(const std::string_view name) const& noexcept
	{
		for (const auto& [key, value] : fields)
		{
			if (std::ranges::equal(key, name, CaseInsensitiveEquals))
			{
				return value;
			}
		}

		return none;
	}

	Array<std::string_view> HTTPHeaders::all(const std::string_view name) const&
	{
		Array<std::string_view> result;

		for (const auto& [key, value] : fields)
		{
			if (std::ranges::equal(key, name, CaseInsensitiveEquals))
			{
				result.emplace_back(value);
			}
		}

		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Formatter
	//
	////////////////////////////////////////////////////////////////

	void Formatter(FormatData& formatData, const HTTPErrorCode value)
	{
		formatData.string.append(ToString(value));
	}

	////////////////////////////////////////////////////////////////
	//
	//	getAsJSON
	//
	////////////////////////////////////////////////////////////////

	Result<JSON, HTTPBodyError> HTTPResponse::getAsJSON() const
	{
		if (isSaved())
		{
			return Err{ HTTPBodyError::NotInMemory };
		}
		if (m_body.isEmpty())
		{
			return Err{ HTTPBodyError::Empty };
		}

		const std::string_view text{ reinterpret_cast<const char*>(m_body.data()), m_body.size() };
		JSON json = JSON::Parse(text);
		if (json.isInvalid())
		{
			return Err{ HTTPBodyError::InvalidJSON };
		}

		return json;
	}
}
