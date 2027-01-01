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

# include <Siv3D/RegExp.hpp>
# include "RegExpDetail.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	RegExp::RegExp(const StringView pattern)
		: pImpl{ std::make_shared<RegExpDetail>(pattern) }
	{
		if (not pImpl->isValid())
		{
			pImpl.reset();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isValid
	//
	////////////////////////////////////////////////////////////////

	bool RegExp::isValid() const noexcept
	{
		return (pImpl != nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	operator bool
	//
	////////////////////////////////////////////////////////////////

	RegExp::operator bool() const noexcept
	{
		return isValid();
	}

	////////////////////////////////////////////////////////////////
	//
	//	fullMatch
	//
	////////////////////////////////////////////////////////////////

	bool RegExp::fullMatch(const StringView s) const
	{
		return (pImpl && pImpl->fullMatch(s));
	}

	////////////////////////////////////////////////////////////////
	//
	//	match
	//
	////////////////////////////////////////////////////////////////

	MatchResults RegExp::match(const StringView s) const
	{
		return pImpl ? pImpl->match(s) : MatchResults{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	search
	//
	////////////////////////////////////////////////////////////////

	MatchResults RegExp::search(const StringView s) const
	{
		return pImpl ? pImpl->search(s) : MatchResults{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	findAll
	//
	////////////////////////////////////////////////////////////////

	Array<MatchResults> RegExp::findAll(const StringView s) const
	{
		return pImpl ? pImpl->findAll(s) : Array<MatchResults>{};
	}

	////////////////////////////////////////////////////////////////
	//
	//	replaceFirst
	//
	////////////////////////////////////////////////////////////////

	String RegExp::replaceFirst(const StringView s, const StringView replacement) const
	{
		return pImpl ? pImpl->replaceFirst(s, replacement) : s.toString();
	}

	////////////////////////////////////////////////////////////////
	//
	//	replaceAll
	//
	////////////////////////////////////////////////////////////////

	String RegExp::replaceAll(const StringView s, const StringView replacement) const
	{
		return pImpl ? pImpl->replaceAll(s, replacement) : s.toString();
	}

	String RegExp::replaceAll(const StringView s, const FunctionRef<String(const MatchResults&)> replacementFunc) const
	{
		// A callback can reassign this RegExp while the search is in progress.
		const auto impl = pImpl;
		return impl ? impl->replaceAll(s, replacementFunc) : s.toString();
	}

	inline namespace Literals
	{
		inline namespace RegExpLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_re
			//
			////////////////////////////////////////////////////////////////

			RegExp operator ""_re(const char32* s, const size_t length) noexcept
			{
				return RegExp{ StringView{ s, length } };
			}
		}
	}
}
