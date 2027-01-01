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

# include "Siv3DTest.hpp"
# include <algorithm>
# include <random>

namespace
{
	size_t ReferenceDistance(const StringView a, const StringView b)
	{
		Grid<size_t> d(b.size() + 1, a.size() + 1);
		for (size_t j = 0; j <= b.size(); ++j)
		{
			d[0][j] = j;
		}
		for (size_t i = 1; i <= a.size(); ++i)
		{
			d[i][0] = i;
			for (size_t j = 1; j <= b.size(); ++j)
			{
				const size_t replace = (a[i - 1] != b[j - 1]);
				d[i][j] = std::min({ d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + replace });
			}
		}
		return d[a.size()][b.size()];
	}

	void CheckDistance(const StringView a, const StringView b)
	{
		const size_t expected = ReferenceDistance(a, b);
		const auto check = [expected](const StringView from, const StringView to)
		{
			CAPTURE(from.size(), to.size());
			const String owner{ from };
			CHECK(from.levenshteinDistanceFrom(to) == expected);
			CHECK(from.levenshteinDistanceTo(to) == expected);
			CHECK(owner.levenshteinDistanceFrom(to) == expected);
			CHECK(owner.levenshteinDistanceTo(to) == expected);
		};
		check(a, b);
		check(b, a);
	}
}

TEST_CASE("Levenshtein.utf32")
{
	CheckDistance({}, {});
	CheckDistance({}, U"\u4E00\U0001F600");
	CheckDistance(U"ab", U"ba");
	CheckDistance(U"kitten", U"sitting");
	CheckDistance(U"same", U"same");
	CheckDistance(U"prefix-suffix", U"prefix-insert-suffix");
	CheckDistance(U"prefix-abc-suffix", U"prefix-bca-suffix");
	CheckDistance(U"a\0b"_sv, U"a\0c"_sv);
	CheckDistance(U"x\0y"_sv, U"z\0w"_sv);
	CheckDistance(U"ab", U"a\0b"_sv);
	CheckDistance(U"\U0001F600", U"\U0001F601");
	CheckDistance(U"\u00E9", U"e\u0301");
}

TEST_CASE("Levenshtein.word_boundaries")
{
	for (const size_t n : { 1, 7, 31, 32, 33, 63, 64, 65, 127, 128, 129, 257 })
	{
		CAPTURE(n);
		CheckDistance(String(n, U'x'), String(n, U'y'));

		// All 17 code points share their low 16 bits. Keep both ends different
		// so trimming common prefixes and suffixes cannot move the boundary.
		String a, b{ U"+" };
		for (size_t i = 0; i < n; ++i)
		{
			const char32 ch = static_cast<char32>(U'A' + (i % 17) * 0x10000);
			a += ch;
			b += ((i % 5 == 0) ? U'A' : ch);
		}
		b += U'-';
		CheckDistance(a, b);
	}

	// Distinct keys in consecutive blocks, with a match shifted by a whole block.
	String unique;
	for (size_t i = 0; i < 257; ++i)
	{
		unique += static_cast<char32>(0x10000 + i * 256);
	}
	const StringView view{ unique };
	CheckDistance(view.substr(0, 193), view.substr(64));
}

TEST_CASE("Levenshtein.mixed_edits")
{
	std::mt19937 rng{ 42 };
	const auto text = [&](const size_t length)
	{
		String result;
		result.reserve(length);
		for (size_t i = 0; i < length; ++i)
		{
			result += static_cast<char32>(U'あ' + (rng() % 12));
		}
		return result;
	};

	for (const size_t n : { 15, 63, 64, 65, 128, 255, 256, 257 })
	{
		CAPTURE(n);
		const String a = text(n);
		const String b = text(n + 77);
		CheckDistance(a, b);
		CheckDistance((U"prefix" + a + U"tail"), (U"prefix" + b + U"tail"));
	}
}
