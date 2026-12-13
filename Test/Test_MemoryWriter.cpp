//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------
# include "CodecIOTest.hpp"

TEST_CASE("MemoryWriter.positionAndReuse")
{
	MemoryWriter writer;
	IWriter& out = writer;
	REQUIRE(out.isOpen());
	CHECK_FALSE(out.setPos(-1));
	CHECK(out.getPos() == 0);
	CHECK(out.write(nullptr, -1) == 0);
	CHECK(out.writeBytes({}) == 0);

	writer.reserve(64);
	const auto capacity = writer.getBlob().capacity();
	REQUIRE(capacity >= 64);
	REQUIRE(out.setPos(3));
	CHECK(out.size() == 0);
	REQUIRE(out.write(uint8{ 42 }));
	CHECK(out.getPos() == 4);
	CHECK(writer.getBlob() == Blob{ "\0\0\0*", 4 });

	REQUIRE(out.setPos(1));
	const std::array bytes{ Byte{ 11 }, Byte{ 22 } };
	REQUIRE(out.writeBytes(bytes) == 2);
	CHECK(out.size() == 4);
	CHECK(writer.seekToEnd() == 4);
	CHECK(writer.extractBlob() == Blob{ "\0\x0B\x16*", 4 });
	CHECK(out.size() == 0);
	CHECK(out.getPos() == 0);

	writer.reserve(capacity);
	REQUIRE(out.write(bytes));
	writer.clear();
	CHECK(writer.getBlob().capacity() >= capacity);
	CHECK(out.getPos() == 0);
	CHECK(out.size() == 0);
}

TEST_CASE("MemoryWriter.copyAndMove")
{
	MemoryWriter first;
	REQUIRE(first.write("abc", 3) == 3);
	REQUIRE(first.setPos(1));

	MemoryWriter copy{ first };
	REQUIRE(copy.write('X'));
	CHECK(copy.getBlob() == Blob{ "aXc", 3 });
	CHECK(first.getBlob() == Blob{ "abc", 3 });

	MemoryWriter moved{ std::move(first) };
	CHECK(moved.getPos() == 1);
	CHECK(first.getPos() == 0);
	CHECK(first.size() == 0);
	REQUIRE(first.write('Z'));
	CHECK(first.getBlob() == Blob{ "Z", 1 });

	first = std::move(moved);
	CHECK(first.getPos() == 1);
	CHECK(first.getBlob() == Blob{ "abc", 3 });
	CHECK(moved.getPos() == 0);
	CHECK(moved.size() == 0);
	copy = first;
	CHECK(copy.getBlob() == first.getBlob());
	CHECK(copy.getPos() == first.getPos());
}

TEST_CASE("MemoryWriter.selfWrite")
{
	MemoryWriter writer;
	REQUIRE(writer.write("abcd", 4) == 4);
	const Blob& data = writer.getBlob();

	REQUIRE(writer.setPos(1));
	CHECK(writer.write(data.data(), 3) == 3);
	CHECK(data == Blob{ "aabc", 4 });
	REQUIRE(writer.setPos(0));
	CHECK(writer.write(data.data() + 1, 3) == 3);
	CHECK(data == Blob{ "abcc", 4 });

	REQUIRE(writer.setPos(3));
	REQUIRE(writer.write(data.data(), 4) == 4);
	CHECK(data == Blob{ "abcabcc", 7 });
	CHECK(writer.writeBytes(data.subspan(3)) == 4);
	CHECK(data == Blob{ "abcabccabcc", 11 });
}

TEST_CASE("MemoryWriter.partialValue")
{
	Test::LimitedWriter limited{ 2 };
	IWriter& out = limited;
	const std::array bytes{ Byte{ 1 }, Byte{ 2 }, Byte{ 3 } };
	CHECK_FALSE(out.write(bytes));
	CHECK(out.getPos() == 2);
	CHECK(limited.getBlob() == Blob{ bytes.data(), 2 });
	CHECK(out.writeBytes(bytes) == 0);
}
