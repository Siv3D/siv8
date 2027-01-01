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

# include "RegExpDetail.hpp"
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	namespace
	{
		struct RegexInput
		{
			const OnigUChar* begin;
			const OnigUChar* end;

			explicit RegexInput(const StringView s) noexcept
				: begin{ reinterpret_cast<const OnigUChar*>(s.empty() ? U"" : s.data()) }
				, end{ begin + s.size_bytes() } {}
		};

		struct MatchRegion
		{
			OnigRegion region;

			MatchRegion()
			{
				::onig_region_init(&region);
			}

			MatchRegion(const MatchRegion&) = delete;
			MatchRegion& operator =(const MatchRegion&) = delete;

			~MatchRegion()
			{
				::onig_region_free(&region, 0);
			}

			[[nodiscard]]
			size_t begin(const int32 group = 0) const noexcept
			{
				return (region.beg[group] / sizeof(char32));
			}

			[[nodiscard]]
			size_t end(const int32 group = 0) const noexcept
			{
				return (region.end[group] / sizeof(char32));
			}

			[[nodiscard]]
			MatchResults captures(const StringView s) const
			{
				Array<StringView> matches(Arg::reserve = static_cast<size_t>(region.num_regs));

				for (int32 i = 0; i < region.num_regs; ++i)
				{
					if (region.beg[i] == ONIG_REGION_NOTPOS)
					{
						matches.emplace_back();
						continue;
					}

					const size_t pos = begin(i);
					matches.push_back(s.substr(pos, (end(i) - pos)));
				}

				return MatchResults{ std::move(matches) };
			}
		};

		template <class Fty>
		[[nodiscard]]
		static bool ForEachMatch(const OnigRegex regex, const StringView s, Fty&& onMatch)
		{
			const RegexInput input{ s };
			MatchRegion match;
			const OnigUChar* start = input.begin;

			for (;;)
			{
				const int32 position = ::onig_search(regex, input.begin, input.end, start, input.end, &match.region, ONIG_OPTION_NONE);

				if (position < 0)
				{
					return (position == ONIG_MISMATCH);
				}

				onMatch(match);

				// \K can move the reported beginning past characters consumed by the pattern.
				start = (input.begin + match.region.end[0]);
				if (position == match.region.end[0])
				{
					if (start == input.end)
					{
						return true;
					}

					start += sizeof(char32);
				}
			}
		}

		template <class Fty>
		[[nodiscard]]
		static String ReplaceAll(const OnigRegex regex, const StringView s, Fty&& replacement)
		{
			String result;
			size_t copied = 0;

			const bool success = ForEachMatch(regex, s, [&](const MatchRegion& match)
			{
				// A \K inside a lookbehind can include text already replaced.
				if (copied < match.begin())
				{
					result.append(s.substr(copied, (match.begin() - copied)));
				}

				result.append(replacement(match));
				copied = match.end();
			});

			if (not success)
			{
				return s.toString();
			}

			result.append(s.substr(copied));
			return result;
		}
	}

	RegExp::RegExpDetail::RegExpDetail(const StringView pattern)
	{
		const RegexInput input{ pattern };
		OnigErrorInfo error;
		if (const int32 r = ::onig_new(&m_regex, input.begin, input.end,
			ONIG_OPTION_DEFAULT, ONIG_ENCODING_UTF32_LE, ONIG_SYNTAX_RUBY, &error);
			r != ONIG_NORMAL)
		{
			char message[ONIG_MAX_ERROR_MESSAGE_LEN];
			::onig_error_code_to_str(reinterpret_cast<OnigUChar*>(message), r, &error);
			LOG_FAIL(fmt::format("❌ RegExp: Failed to create a regex object ({})", message));
		}
	}

	RegExp::RegExpDetail::~RegExpDetail()
	{
		::onig_free(m_regex);
	}

	bool RegExp::RegExpDetail::isValid() const noexcept
	{
		return (m_regex != nullptr);
	}

	bool RegExp::RegExpDetail::fullMatch(const StringView s) const
	{
		const RegexInput input{ s };
		return (0 <= ::onig_match(m_regex, input.begin, input.end, input.begin, nullptr, ONIG_OPTION_MATCH_WHOLE_STRING));
	}

	MatchResults RegExp::RegExpDetail::match(const StringView s) const
	{
		const RegexInput input{ s };
		MatchRegion match;
		if (::onig_match(m_regex, input.begin, input.end, input.begin, &match.region, ONIG_OPTION_NONE) < 0)
		{
			return{};
		}

		return match.captures(s);
	}

	MatchResults RegExp::RegExpDetail::search(const StringView s) const
	{
		const RegexInput input{ s };
		MatchRegion match;
		if (::onig_search(m_regex, input.begin, input.end, input.begin, input.end, &match.region, ONIG_OPTION_NONE) < 0)
		{
			return{};
		}

		return match.captures(s);
	}

	Array<MatchResults> RegExp::RegExpDetail::findAll(const StringView s) const
	{
		Array<MatchResults> results;
		const bool success = ForEachMatch(m_regex, s, [&](const MatchRegion& match)
		{
			results.push_back(match.captures(s));
		});

		if (not success)
		{
			return{};
		}

		return results;
	}

	String RegExp::RegExpDetail::replaceFirst(const StringView s, const StringView replacement) const
	{
		const RegexInput input{ s };
		MatchRegion match;
		if (::onig_search(m_regex, input.begin, input.end, input.begin, input.end, &match.region, ONIG_OPTION_NONE) < 0)
		{
			return s.toString();
		}

		String result;
		result.reserve(s.size() - (match.end() - match.begin()) + replacement.size());
		result.append(s.substr(0, match.begin()));
		result.append(replacement);
		result.append(s.substr(match.end()));
		return result;
	}

	String RegExp::RegExpDetail::replaceAll(const StringView s, const StringView replacement) const
	{
		return ReplaceAll(m_regex, s, [replacement](const MatchRegion&) { return replacement; });
	}

	String RegExp::RegExpDetail::replaceAll(const StringView s, const FunctionRef<String(const MatchResults&)> replacementFunc) const
	{
		return ReplaceAll(m_regex, s, [&](const MatchRegion& match)
		{
			return replacementFunc(match.captures(s));
		});
	}
}
