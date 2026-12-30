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
# include <Siv3D/RegExp.hpp>
# include <ThirdParty/Oniguruma/oniguruma.h>

namespace s3d
{
	class RegExp::RegExpDetail
	{
	public:

		explicit RegExpDetail(StringView pattern);

		RegExpDetail(const RegExpDetail&) = delete;
		RegExpDetail& operator =(const RegExpDetail&) = delete;

		~RegExpDetail();

		[[nodiscard]]
		bool isValid() const noexcept;

		[[nodiscard]]
		bool fullMatch(StringView s) const;

		[[nodiscard]]
		MatchResults match(StringView s) const;

		[[nodiscard]]
		MatchResults search(StringView s) const;

		[[nodiscard]]
		Array<MatchResults> findAll(StringView s) const;

		[[nodiscard]]
		String replaceFirst(StringView s, StringView replacement) const;

		[[nodiscard]]
		String replaceAll(StringView s, StringView replacement) const;

		[[nodiscard]]
		String replaceAll(StringView s, FunctionRef<String(const MatchResults&)> replacementFunc) const;

	private:

		OnigRegex m_regex = nullptr;
	};
}
