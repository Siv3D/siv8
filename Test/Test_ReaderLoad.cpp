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

# include "CodecIOTest.hpp"

TEST_CASE("ReaderLoad.borrowedAndChunked")
{
	Test::ChunkedReader csvReader{ "PACKa,b\n" };
	csvReader.setPos(4);
	const CSV csv = CSV::Load(csvReader);
	REQUIRE(csv.columns(0) == 2);
	CHECK(csv[0][0] == U"a");
	CHECK(csv[0][1] == U"b");
	CHECK(csvReader.getPos() == csvReader.size());

	Test::ChunkedReader iniReader{ "PACKa=42\n" };
	iniReader.setPos(4);
	const auto ini = INI::LoadResult(iniReader);
	REQUIRE(ini);
	CHECK(ini->getGlobal<int32>(U"a") == 42);
	CHECK(iniReader.getPos() == iniReader.size());

	Test::ChunkedReader jsonReader{ "PACKnull" };
	IReader& reader = jsonReader;
	reader.setPos(4);
	CHECK(JSON::Load(reader, AllowExceptions::Yes).isNull());
	CHECK(reader.getPos() == reader.size());

	for (const std::string_view text : { "a=1\nb=2\n", "a=1\n\xEF\xBB\xBF" "b=2\n" })
	{
		Test::ChunkedReader tomlReader{ text };
		tomlReader.setPos(4);
		const TOML toml = TOML::Load(tomlReader);
		REQUIRE(toml);
		CHECK_FALSE(toml.contains(U"a"));
		CHECK(toml[U"b"].get<int32>() == 2);
		CHECK(tomlReader.getPos() == tomlReader.size());
	}
}

TEST_CASE("ReaderLoad.incomplete")
{
	const Blob bytes{ "a=42", 4 };
	Test::ChunkedReader reader{ bytes, 2 };
	CSV csv;
	CHECK_FALSE(csv.load(reader));
	CHECK(csv.isInvalid());
	CHECK(reader.getPos() == 2);

	reader.setPos(0);
	INI ini;
	CHECK_FALSE(ini.load(reader));
	CHECK(ini.isInvalid());
	CHECK(reader.getPos() == 2);

	reader.setPos(0);
	CHECK_FALSE(TOML::LoadResult(reader));
	CHECK(reader.getPos() == 2);

	reader.setPos(0);
	JSON json;
	CHECK_THROWS_AS(json.load(reader, AllowExceptions::Yes), Error);
	CHECK(json.isInvalid());
	CHECK(reader.getPos() == 2);
}

TEST_CASE("ReaderLoad.ownershipAndBoundaries")
{
	MemoryReader owned{ "a=42", 4 };
	CHECK(INI::Load(owned).isValid());
	CHECK(owned.isOpen());
	owned.setPos(0);
	CHECK(INI::Load(std::move(owned)).isValid());
	CHECK_FALSE(owned.isOpen());

	MemoryViewReader empty{ "", 0 };
	CHECK(CSV::LoadResult(empty).has_value());
	CHECK(INI::LoadResult(empty).has_value());
	CHECK(TOML::LoadResult(empty).has_value());
	CHECK(JSON::Load(empty).isInvalid());

	Test::ChunkedReader utf16{ std::string_view{ "PACK\xFF\xFE" "a\0", 8 } };
	utf16.setPos(4);
	CHECK_FALSE(TOML::LoadResult(utf16));
}
