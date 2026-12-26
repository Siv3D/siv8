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
