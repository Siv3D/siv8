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

TEST_CASE("TupleFormatter")
{
	CHECK(Format(std::tuple{}) == U"()");
	{
		const std::tuple<int32, String, double, char32, Optional<int32>> t(111, U"bbb", 123.4567, U'あ', none);
		FormatData formatData;
		Formatter(formatData, t);
		CHECK((formatData.string) == (U"(111, \"bbb\", 123.4567, 'あ', none)"));
	}

	const String text = U"abc";
	const std::pair<const String&, char32> pair{ text, U'あ' };
	CHECK(Format(pair) == U"(\"abc\", 'あ')");
	CHECK(Format(std::tuple{ 1, pair }) == U"(1, (\"abc\", 'あ'))");
}

TEST_CASE("TupleFormatter.splitAt")
{
	const String text = U"a\"\nb";
	const StringView expected = UR"(("a\"", "\nb"))";
	CHECK(Format(text.splitAt(2)) == expected);
	CHECK(Format(StringView{ text }.splitAt(2)) == expected);
	CHECK(Format(U"abc"_sv.splitAt(3)) == UR"(("abc", ""))");
}

TEST_CASE("TupleFormatter.SinCos")
{
	CHECK(Format(Math::SinCos(0)) == U"(0, 1)");
	const auto result = FastMath::SinCos(0.5);
	CHECK(Format(result) == Format(U"(", result.sin, U", ", result.cos, U")"));
}
