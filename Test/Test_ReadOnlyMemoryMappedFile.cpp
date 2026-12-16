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
# include <cstring>
# include <limits>
# include <type_traits>

TEST_CASE("ReadOnlyMemoryMappedFile.zero_length_unaligned_map")
{
	ScopedLogSilencer silence;
	ReadOnlyMemoryMappedFile file{ U"../../Test/data/text/utf8_chars.txt" };
	REQUIRE(file.isOpen());
	for (const size_t offset : { size_t{ 0 }, size_t{ 1 }, size_t{ 99 } })
	{
		CAPTURE(offset);
		const auto empty = file.map(offset, 0);
		CHECK_FALSE(empty);
		CHECK(empty.data == nullptr);
		CHECK(empty.size == 0);
		CHECK(file.mapAll()); // A rejected request must not occupy the mapping slot.
		file.unmap();
	}
}

TEST_CASE("ReadOnlyMemoryMappedFile.rejects_directory")
{
	ScopedLogSilencer silence;
	ReadOnlyMemoryMappedFile file;
	CHECK_FALSE(file.open(U"../../Test/data/text/"));
	CHECK_FALSE(file.isOpen());
	CHECK(file.path().isEmpty());
	CHECK(file.size() == 0);
}

[[nodiscard]]
static std::string CreateTestData()
{
	std::string s;

	for (auto ch : std::string{ "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789" })
	{
		s.append(98, ch);
		s.append("\r\n");
	}

	return s;
}

TEST_CASE("ReadOnlyMemoryMappedFile.TextFileTest")
{
	const std::string testData = CreateTestData();
	{
		ReadOnlyMemoryMappedFile file{ U"../../Test/data/text/utf8_chars.txt" };
		CHECK(file.isOpen());
		CHECK(static_cast<bool>(file));
		CHECK((file.size()) == (6200u));

		{
			const auto mapped = file.mapAll();
			REQUIRE(mapped);
			CHECK((mapped.size) == (6200u));

			std::string s(static_cast<const char*>(mapped.data), mapped.size);
			CHECK((s) == (testData));

			CHECK_FALSE(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}

		{
			const auto mapped = file.map(0, 0);
			CHECK(mapped.data == nullptr);
			CHECK((mapped.size) == (0u));

			CHECK(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}

		{
			const auto mapped = file.map(0, 200);
			REQUIRE(mapped);
			CHECK((mapped.size) == (200u));

			std::string s(static_cast<const char*>(mapped.data), mapped.size);
			CHECK((s) == (testData.substr(0, 200)));

			CHECK_FALSE(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}

		{
			const auto mapped = file.map(100, 200);
			REQUIRE(mapped);
			CHECK((mapped.size) == (200u));

			std::string s(static_cast<const char*>(mapped.data), mapped.size);
			CHECK((s) == (testData.substr(100, 200)));

			CHECK_FALSE(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}
	}
}


TEST_CASE("ReadOnlyMemoryMappedFile.ImageFileTest")
{
	const Blob testData{ U"example/windmill.png" };

	{
		ReadOnlyMemoryMappedFile file{ U"example/windmill.png" };
		CHECK(file.isOpen());
		CHECK(static_cast<bool>(file));
		CHECK((file.size()) == (static_cast<int64>(testData.size())));

		{
			const auto mapped = file.mapAll();
			REQUIRE(mapped);

			Blob blob{ mapped.data, mapped.size };
			CHECK((blob) == (testData));

			CHECK_FALSE(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}
	}

	{
		ReadOnlyMemoryMappedFile file{ U"example/windmill.png" };
		CHECK(file.isOpen());
		CHECK(static_cast<bool>(file));
		CHECK((file.size()) == (static_cast<int64>(testData.size())));

		{
			const auto mapped = file.map(100'000, 100'000);
			REQUIRE(mapped);

			Blob blob{ mapped.data, mapped.size };
			CHECK((blob) == (Blob{ (testData.data() + 100'000), 100'000 }));

			CHECK_FALSE(file.mapAll());
			CHECK_FALSE(file.map(0, 0));
			CHECK_FALSE(file.map(0, 100));
			file.unmap();
		}
	}
}

TEST_CASE("ReadOnlyMemoryMappedFile.clamps_to_end_and_rejects_large_offsets")
{
	ScopedLogSilencer silence;
	const FilePath path = U"../../Test/data/text/utf8_chars.txt";
	const Blob expected{ path };
	REQUIRE(expected.size() > 10);
	ReadOnlyMemoryMappedFile file{ path };
	REQUIRE(file.isOpen());
	for (const size_t offset : { size_t{ 0 }, expected.size() - 1 })
	{
		const auto mapped = file.map(offset, std::numeric_limits<size_t>::max());
		REQUIRE(mapped);
		CHECK(mapped.size == (expected.size() - offset));
		CHECK(std::memcmp(mapped.data, expected.data() + offset, mapped.size) == 0);
		file.unmap();
	}
	for (const size_t offset : { expected.size(), expected.size() + 1, std::numeric_limits<size_t>::max() })
	{
		CHECK_FALSE(file.map(offset, 1));
		REQUIRE(file.mapAll());
		file.unmap();
	}
	CHECK(file.size() == static_cast<int64>(expected.size()));
}

TEST_CASE("ReadOnlyMemoryMappedFile.resource_and_file_transitions")
{
	ScopedLogSilencer silence;
	const auto resource = Resource(U"engine/texture/box-shadow/64.png");
	const Blob expected{ resource };
	REQUIRE(expected.size() > 32);
	const auto path = Test::OutputPath(U"mapped/resource-copy.bin");
	REQUIRE(expected.save(path));
	ReadOnlyMemoryMappedFile file;
	for (const auto& source : { resource, path, resource, path })
	{
		REQUIRE(file.open(source));
		CHECK(file.path() == FileSystem::FullPath(source));
		CHECK(file.size() == static_cast<int64>(expected.size()));
		CHECK_FALSE(file.map(1, 0));
		CHECK_FALSE(file.isMapped());
		const auto mapped = file.map(1, 31);
		REQUIRE(mapped);
		CHECK(file.isMapped());
		CHECK(mapped.size == 31);
		CHECK(std::memcmp(mapped.data, expected.data() + 1, 31) == 0);
		CHECK_FALSE(file.mapAll());
		CHECK_FALSE(file.map(2, 1));
		CHECK(std::memcmp(mapped.data, expected.data() + 1, 31) == 0);
		file.unmap();
		CHECK_FALSE(file.isMapped());
		file.unmap();
		REQUIRE(file.mapAll());
		REQUIRE(file.open(file.path()));
		REQUIRE(file.mapAll());
	}
	file.close();
	CHECK_FALSE(file.open(Resource(U"missing-resource/mapped-file.bin")));
	CHECK_FALSE(file.isOpen());
	CHECK(file.path().isEmpty());
}
