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

# include <Siv3D/JSON.hpp>
# include <Siv3D/Unicode.hpp>
# include <algorithm>
# include <charconv>

namespace s3d
{
	namespace
	{
		// Tokens are object keys until the current node is known to be an array.
		template <class Node>
		[[nodiscard]]
		static Node* ResolvePointer(Node& root, const Array<std::string>& tokens)
		{
			auto* node = &root;
			for (const auto& token : tokens)
			{
				if (node->is_object())
				{
					const auto it = node->find(token);
					if (it == node->end())
					{
						return nullptr;
					}
					node = &*it;
				}
				else if (node->is_array())
				{
					if ((token.size() > 1) && (token.front() == '0'))
					{
						return nullptr;
					}

					size_t index = 0;
					const char* const end = (token.data() + token.size());
					const auto [ptr, ec] = std::from_chars(token.data(), end, index);
					if ((ec != std::errc{}) || (ptr != end) || (index >= node->size()))
					{
						return nullptr;
					}
					node = &(*node)[index];
				}
				else
				{
					return nullptr;
				}
			}
			return node;
		}

		[[noreturn]]
		static void ThrowMissingPath(const JSONPointer& path)
		{
			throw Error{ U"JSON::at(): Cannot resolve JSON Pointer " + path.format() };
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	JSONPointerError
	//
	////////////////////////////////////////////////////////////////

	String JSONPointerError::message() const
	{
		FormatData data;
		Formatter(data, *this);
		return std::move(data.string);
	}

	void Formatter(FormatData& formatData, const JSONPointerError& error)
	{
		formatData.string += U"JSON Pointer at position ";
		formatData.string += ToString(error.position);
		switch (error.code)
		{
		case JSONPointerErrorCode::ExpectedSlash:
			formatData.string += U": Expected '/'";
			break;
		case JSONPointerErrorCode::InvalidEscape:
			formatData.string += U": Expected '~0' or '~1'";
			break;
		case JSONPointerErrorCode::InvalidUnicode:
			formatData.string += U": Invalid Unicode code point";
			break;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	JSONPointer
	//
	////////////////////////////////////////////////////////////////

	JSONPointer::JSONPointer(const StringView path)
	{
		auto result = Parse(path);
		if (not result)
		{
			throw Error{ result.error().message() };
		}
		m_tokens = std::move(result->m_tokens);
	}

	Result<JSONPointer, JSONPointerError> JSONPointer::Parse(const StringView path)
	{
		JSONPointer result;
		if (path.isEmpty())
		{
			return result;
		}
		if (path.front() != U'/')
		{
			return Err{ JSONPointerError{ JSONPointerErrorCode::ExpectedSlash, 0 } };
		}
		if (const auto valid = Unicode::ValidateUTF32(path); not valid)
		{
			return Err{ JSONPointerError{ JSONPointerErrorCode::InvalidUnicode, valid.error() } };
		}

		result.m_tokens.reserve(static_cast<size_t>(std::ranges::count(path, U'/')));
		String decoded;
		for (size_t start = 1; ; )
		{
			const size_t slash = path.find(U'/', start);
			const StringView token = path.substr(start, (slash - start));
			if (token.contains(U'~'))
			{
				decoded.clear();
				for (size_t i = 0; i < token.size(); ++i)
				{
					if (token[i] != U'~')
					{
						decoded.push_back(token[i]);
						continue;
					}
					if (((i + 1) == token.size()) || ((token[i + 1] != U'0') && (token[i + 1] != U'1')))
					{
						return Err{ JSONPointerError{ JSONPointerErrorCode::InvalidEscape, (start + i) } };
					}
					decoded.push_back((token[++i] == U'0') ? U'~' : U'/');
				}
				result.m_tokens.push_back(Unicode::ToUTF8(decoded));
			}
			else
			{
				result.m_tokens.push_back(Unicode::ToUTF8(token));
			}

			if (slash == StringView::npos)
			{
				return result;
			}
			start = (slash + 1);
		}
	}

	bool JSONPointer::isRoot() const noexcept
	{
		return m_tokens.isEmpty();
	}

	size_t JSONPointer::size() const noexcept
	{
		return m_tokens.size();
	}

	JSONPointer JSONPointer::parent() const
	{
		if (isRoot())
		{
			throw Error{ U"JSONPointer::parent(): The root has no parent" };
		}

		JSONPointer result;
		result.m_tokens.assign(m_tokens.begin(), (m_tokens.end() - 1));
		return result;
	}

	String JSONPointer::back() const
	{
		if (isRoot())
		{
			throw Error{ U"JSONPointer::back(): The root has no tokens" };
		}
		return Unicode::FromUTF8(m_tokens.back());
	}

	String JSONPointer::format() const
	{
		FormatData data;
		Formatter(data, *this);
		return std::move(data.string);
	}

	void Formatter(FormatData& formatData, const JSONPointer& path)
	{
		for (const auto& token : path.m_tokens)
		{
			formatData.string.push_back(U'/');
			for (const char32 ch : Unicode::FromUTF8(token))
			{
				if (ch == U'~')
				{
					formatData.string += U"~0";
				}
				else if (ch == U'/')
				{
					formatData.string += U"~1";
				}
				else
				{
					formatData.string.push_back(ch);
				}
			}
		}
	}

	JSONPointer& JSONPointer::operator /=(const StringView token)
	{
		auto key = Unicode::ToUTF8(token);
		if (key.empty() && not token.isEmpty())
		{
			throw Error{ U"JSONPointer::operator /=(): Invalid Unicode code point" };
		}
		m_tokens.push_back(std::move(key));
		return *this;
	}

	JSONPointer& JSONPointer::operator /=(const size_t index)
	{
		m_tokens.push_back(std::to_string(index));
		return *this;
	}

	JSONPointer& JSONPointer::operator /=(const JSONPointer& suffix)
	{
		m_tokens.append(suffix.m_tokens);
		return *this;
	}

	inline namespace Literals
	{
		inline namespace JSONLiterals
		{
			JSONPointer operator ""_jsonPointer(const char32_t* str, const size_t length)
			{
				return JSONPointer{ StringView{ str, length } };
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	JSON
	//
	////////////////////////////////////////////////////////////////

	bool JSON::contains(const JSONPointer& path) const
	{
		return (ResolvePointer(getConstRef(), path.m_tokens) != nullptr);
	}

	Optional<JSON> JSON::find(const JSONPointer& path) &
	{
		// Do not detach a read-only child on a miss. Mutable access to a hit needs its own copy.
		if (std::holds_alternative<std::reference_wrapper<const json_base>>(m_json) && not contains(path))
		{
			return none;
		}
		if (auto* value = ResolvePointer(getRef(), path.m_tokens))
		{
			return JSON(std::ref(*value));
		}
		return none;
	}

	Optional<JSON> JSON::find(const JSONPointer& path) const&
	{
		if (const auto* value = ResolvePointer(getConstRef(), path.m_tokens))
		{
			return JSON(std::cref(*value));
		}
		return none;
	}

	JSON JSON::at(const JSONPointer& path) &
	{
		if (auto value = find(path))
		{
			return std::move(*value);
		}
		ThrowMissingPath(path);
	}

	const JSON JSON::at(const JSONPointer& path) const&
	{
		if (auto value = find(path))
		{
			return std::move(*value);
		}
		ThrowMissingPath(path);
	}
}
