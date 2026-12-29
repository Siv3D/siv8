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
# include <filesystem>
# include <functional>
# include <utility>
# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Windows/Windows.hpp>
# endif

namespace
{
	// Python zipfile, ZIP_STORED. The two regular files a.txt and b.txt contain "first" and "!xyz".
	// Edit the second entry to exercise inputs that ZIPWriter cannot produce.
	[[nodiscard]]
	Blob TwoFileArchive()
	{
		return Base64Value{
			"UEsDBBQAAAAAAAAAIQBX7nGSBQAAAAUAAAAFAAAAYS50eHRmaXJzdFBLAwQUAAAAAAAAACEA"
			"MnQFLQQAAAAEAAAABQAAAGIudHh0IXh5elBLAQIUAxQAAAAAAAAAIQBX7nGSBQAAAAUAAAAF"
			"AAAAAAAAAAAAAACkgQAAAABhLnR4dFBLAQIUAxQAAAAAAAAAIQAydAUtBAAAAAQAAAAFAAAA"
			"AAAAAAAAAACkgSgAAABiLnR4dFBLBQYAAAAAAgACAGYAAABPAAAAAAA="
		}.decodeToBlob();
	}
}

TEST_CASE("ZIPDisk.WriterPublication")
{
	const FilePath root = Test::OutputPath(U"zipdisk/publish/");
	const FilePath path = (root + U"保存.zip");
	const Blob original{ "old", 3 };
	REQUIRE(original.save(path));

	ZIPWriter zip{ path };
	REQUIRE_FALSE(zip);
	CHECK(zip.error().code == ZIPErrorCode::DestinationExists);

	REQUIRE(zip.open(path, { .overwrite = true }));
	REQUIRE(zip.add(U"first", original));
	CHECK_FALSE(zip.addFile(U"missing", (root + U"missing.bin")));
	CHECK_FALSE(zip.close());
	CHECK(Blob{ path } == original);

	REQUIRE(zip.open(path, { .overwrite = true }));
	REQUIRE(zip.add(U"first", original));
	zip.cancel();
	{
		ZIPWriter unfinished{ path, { .overwrite = true } };
		REQUIRE(unfinished.add(U"first", original));
	}
	CHECK(Blob{ path } == original);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);

	const auto race = (root + U"race.zip");
	REQUIRE(zip.open(race));
	REQUIRE(zip.add(U"first", original));
	CHECK_FALSE(FileSystem::Exists(race));
	REQUIRE(original.save(race)); // A competing creator after open() must also win.
	const auto closed = zip.close();
	REQUIRE_FALSE(closed);
	CHECK(closed.error().code == ZIPErrorCode::DestinationExists);
	CHECK(Blob{ race } == original);
	CHECK(FileSystem::DirectoryContents(root).size() == 2);

	REQUIRE(zip.open(path, { .overwrite = true }));
	REQUIRE(zip.add(U"first", original));
	CHECK(Blob{ path } == original);
	REQUIRE(zip.close());
	ZIPReader reader{ path };
	const auto file = reader.extractToBlob(U"first");
	REQUIRE(file);
	CHECK(*file == original);
}

TEST_CASE("ZIPDisk.ParentDirectories")
{
	const FilePath root = Test::OutputPath(U"zipdisk/parents/");
	const FilePath archive = (root + U"保存/sub/archive.zip");
	const FilePath output = (root + U"展開/sub/file.bin");
	const FilePath all = (root + U"一括/sub/all/");
	const FilePath selected = (root + U"選択/sub/files/");
	const Blob original{ "data", 4 };
	ZIPWriter zip{ archive };
	REQUIRE(zip);
	REQUIRE(zip.add(U"a", original));
	REQUIRE(zip.add(U"b", original));
	REQUIRE(zip.close());

	ZIPReader reader{ archive };
	REQUIRE(reader);
	REQUIRE(reader.extractAll(all));
	CHECK(Blob{ all + U"a" } == original);
	CHECK(Blob{ all + U"b" } == original);

	constexpr size_t indices[] = { 1 };
	REQUIRE(reader.extractFiles(indices, selected));
	CHECK_FALSE(FileSystem::Exists(selected + U"a"));
	CHECK(Blob{ selected + U"b" } == original);

	REQUIRE(reader.extractToFile(U"a", output));
	CHECK_FALSE(reader.extractAll(output + U"/sub/all"));
	CHECK(Blob{ output } == original);
}

TEST_CASE("ZIPDisk.ExtractionRace")
{
	// Create the competing destination during extraction, after the output has been opened.
	class CompetingReader final : public MemoryReader
	{
	public:

		using MemoryReader::MemoryReader;
		using MemoryReader::read;
		std::function<bool()> onNextRead;

		int64 read(void* dst, const int64 size) override
		{
			if (auto create = std::exchange(onNextRead, {}); create && (not create()))
			{
				return 0;
			}
			return MemoryReader::read(dst, size);
		}
	};

	const FilePath root = Test::OutputPath(U"zipdisk/race/");
	const FilePath file = (root + U"single");
	const FilePath directory = (root + U"all");
	const Blob original{ "keep", 4 };
	REQUIRE(FileSystem::CreateDirectories(root));
	auto input = std::make_unique<CompetingReader>(TwoFileArchive());
	auto* const view = input.get();
	ZIPReader reader{ std::move(input) };
	REQUIRE(reader);

	view->onNextRead = [&] { return original.save(file); };
	const auto single = reader.extractToFile(U"b.txt", file);
	REQUIRE_FALSE(single);
	CHECK(single.error().code == ZIPErrorCode::DestinationExists);
	CHECK(single.error().entryIndex == size_t{ 1 });
	CHECK(Blob{ file } == original);

	view->onNextRead = [&] { return FileSystem::CreateDirectories(directory); };
	CHECK_FALSE(reader.extractAll(directory, { .overwrite = true }));
	CHECK(FileSystem::IsEmptyDirectory(directory));
	CHECK(FileSystem::DirectoryContents(root).size() == 2);
}

TEST_CASE("ZIPDisk.EncryptedFiles")
{
	const FilePath root = Test::OutputPath(U"zipdisk/encrypted/");
	const FilePath source = (root + U"素材.bin");
	const FilePath archive = (root + U"ゲーム.zip");
	const FilePath output = (root + U"copy.bin");
	const FilePath all = (root + U"all/");
	const FilePath selected = (root + U"selected/");
	const Blob notes{ "data", 4 };
	Blob large(192 * 1024 + 13);
	for (size_t i = 0; i < large.size(); ++i)
	{
		large[i] = static_cast<Byte>(i % 251);
	}
	REQUIRE(large.save(source));
	ZIPWriter zip{ archive, { .password = U"鍵" } };
	REQUIRE(zip.addFile(U"画像/星.bin", source));
	REQUIRE(FileSystem::Remove(source));
	REQUIRE(zip.add(U"notes", notes, ZIPCompression::Store));
	REQUIRE(zip.addDirectory(U"画像/"));
	REQUIRE(zip.addDirectory(U"空"));
	REQUIRE(zip.add(U"empty", {}));
	REQUIRE(zip.close());

	ZIPReader reader{ archive };
	REQUIRE(reader);
	const ZIPDiskOptions options{ .password = U"鍵", .maxOutputBytes = large.size() + notes.size() };
	REQUIRE(reader.extractToFile(U"notes", output, options));
	CHECK(Blob{ output } == notes);
	const auto existing = reader.extractToFile(size_t{ 0 }, output, options);
	REQUIRE_FALSE(existing);
	CHECK(existing.error().code == ZIPErrorCode::DestinationExists);
	CHECK_FALSE(reader.extractToFile(size_t{ 0 }, output, { .password = U"wrong", .overwrite = true }));
	CHECK_FALSE(reader.extractToFile(size_t{ 0 }, output, { .password = U"鍵", .maxOutputBytes = 1, .overwrite = true }));
	CHECK(Blob{ output } == notes);
	REQUIRE(reader.extractToFile(size_t{ 0 }, output, { .password = U"鍵", .overwrite = true }));
	CHECK(Blob{ output } == large);

	const auto limited = reader.extractAll(all, { .password = U"鍵", .maxOutputBytes = options.maxOutputBytes - 1 });
	REQUIRE_FALSE(limited);
	CHECK(limited.error().code == ZIPErrorCode::LimitExceeded);
	CHECK_FALSE(FileSystem::Exists(all));
	REQUIRE(reader.extractAll(all, options));
	CHECK(Blob{ all + U"画像/星.bin" } == large);
	CHECK(Blob{ all + U"notes" } == notes);
	CHECK(FileSystem::IsDirectory(all + U"空"));
	CHECK(FileSystem::IsFile(all + U"empty"));
	CHECK(FileSystem::FileSize(all + U"empty") == 0);
	CHECK_FALSE(reader.extractAll(all, { .password = U"鍵", .overwrite = true }));
	CHECK(Blob{ all + U"画像/星.bin" } == large);

	constexpr size_t indices[] = { 2, 1 };
	REQUIRE(reader.extractFiles(indices, selected, { .password = U"鍵", .maxOutputBytes = notes.size() }));
	CHECK(FileSystem::IsEmptyDirectory(selected + U"画像/"));
	CHECK(Blob{ selected + U"notes" } == notes);
	CHECK_FALSE(FileSystem::Exists(selected + U"empty"));
}

TEST_CASE("ZIPDisk.Rollback")
{
	const FilePath root = Test::OutputPath(U"zipdisk/rollback/");
	const FilePath parent = (root + U"new/");
	const FilePath target = (parent + U"all");
	const FilePath previous = (root + U"previous");
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(previous));

	Blob data = TwoFileArchive();
	REQUIRE(data.size() == 203);
	data[75] ^= Byte{ 1 }; // CRC mismatch after the first file has been written
	ZIPReader reader{ MemoryReader{ std::move(data) } };
	constexpr size_t missing[] = { 0, 2 };
	CHECK_FALSE(reader.extractFiles(missing, target));
	CHECK_FALSE(FileSystem::Exists(parent));

	const auto result = reader.extractAll(target);
	REQUIRE_FALSE(result);
	CHECK(result.error().code == ZIPErrorCode::CorruptData);
	CHECK(result.error().entryIndex == size_t{ 1 });
	const auto single = reader.extractToFile(U"b.txt", previous, { .overwrite = true });
	REQUIRE_FALSE(single);
	CHECK(single.error().code == ZIPErrorCode::CorruptData);
	CHECK(single.error().entryIndex == size_t{ 1 });
	CHECK(Blob{ previous } == original);
	CHECK_FALSE(FileSystem::Exists(target));
	constexpr size_t repeated[] = { 0, 0 };
	CHECK_FALSE(reader.extractFiles(repeated, target));
	CHECK(FileSystem::IsEmptyDirectory(parent));
	CHECK(FileSystem::DirectoryContents(root).size() == 2);

	constexpr size_t first[] = { 0 };
	REQUIRE(reader.extractFiles(first, target));
	CHECK(Blob{ target + U"/a.txt" } == Blob{ "first", 5 });
}

TEST_CASE("ZIPDisk.InvalidEntries")
{
	const FilePath root = Test::OutputPath(U"zipdisk/invalid/");
	REQUIRE(FileSystem::CreateDirectories(root));
	const auto check = [&](Blob data, const ZIPErrorCode expected)
	{
		ZIPReader reader{ MemoryReader{ std::move(data) } };
		REQUIRE(reader);
		const auto result = reader.extractAll(root + U"all");
		REQUIRE_FALSE(result);
		CHECK(result.error().entryIndex == size_t{ 1 });
		CHECK(result.error().code == expected);
		CHECK(FileSystem::IsEmptyDirectory(root));
	};

	const Blob fixture = TwoFileArchive();
	REQUIRE(fixture.size() == 203);
	for (const std::string_view name : { "../xx", "a\\xyz", "AUX.x", "a/./x", "ends.", "a:xyz" })
	{
		CAPTURE(name);
		Blob data = fixture;
		std::memcpy((data.data() + 70), name.data(), name.size()); // Local header
		std::memcpy((data.data() + 176), name.data(), name.size()); // Central directory
		check(std::move(data), ZIPErrorCode::InvalidName);
	}

	for (const Byte type : { Byte{ 0xA1 }, Byte{ 0x11 } }) // Unix symlink and FIFO
	{
		Blob data = fixture;
		data[171] = type;
		check(std::move(data), ZIPErrorCode::Unsupported);
	}
}

TEST_CASE("ZIPDisk.VolumeAliases")
{
	const FilePath root = Test::OutputPath(U"zipdisk/aliases/");
	for (const auto& [first, second] : { std::pair{ U"Case", U"case" }, std::pair{ U"é", U"e\u0301" } })
	{
		const FilePath path = (root + first + U'/');
		REQUIRE(FileSystem::CreateDirectories(path + first));
		const bool aliases = FileSystem::Exists(path + second);
		MemoryWriter buffer;
		ZIPWriter zip{ buffer };
		REQUIRE(zip.add((String{ first } + U"/one"), {}));
		REQUIRE(zip.add((String{ second } + U"/two"), {}));
		REQUIRE(zip.close());
		ZIPReader reader{ MemoryReader{ buffer.extractBlob() } };
		const auto result = reader.extractAll(path + U"all");
		if (aliases)
		{
			REQUIRE_FALSE(result);
			CHECK(((result.error().code == ZIPErrorCode::DuplicateEntry)
				|| (result.error().code == ZIPErrorCode::DestinationExists)));
			CHECK_FALSE(FileSystem::Exists(path + U"all"));
		}
		else
		{
			REQUIRE(result);
			CHECK(FileSystem::IsFile(path + U"all/" + first + U"/one"));
			CHECK(FileSystem::IsFile(path + U"all/" + second + U"/two"));
		}
	}
}

TEST_CASE("ZIPDisk.RejectLinkedParent")
{
	const FilePath root = Test::OutputPath(U"zipdisk/links/");
	const FilePath directory = (root + U"real");
	const FilePath link = (root + U"alias");
	REQUIRE(FileSystem::CreateDirectories(directory));
	const auto alias = FileSystem::NativePath(link);
	std::error_code error;
	std::filesystem::create_directory_symlink(FileSystem::NativePath(directory), alias, error);
# if SIV3D_PLATFORM(WINDOWS)
	if (error.value() == ERROR_PRIVILEGE_NOT_HELD)
	{
		SKIP("Creating symbolic links requires Developer Mode or the corresponding privilege.");
	}
# endif
	REQUIRE_FALSE(error);
	const ScopeExit unlink{ [&]() { std::filesystem::remove(alias, error); } };
	ZIPReader reader{ MemoryReader{ TwoFileArchive() } };
	REQUIRE(reader);
	CHECK_FALSE(reader.extractToFile(U"a.txt", (link + U"/file")));
	CHECK_FALSE(reader.extractToFile(U"a.txt", (link + U"/missing/sub/file")));
	CHECK_FALSE(reader.extractAll(link + U"/all"));
	constexpr size_t indices[] = { 0 };
	CHECK_FALSE(reader.extractFiles(indices, (link + U"/missing/sub/selected")));
	CHECK(FileSystem::IsEmptyDirectory(directory));

	// Creating an archive uses the ordinary single-file save policy.
	for (const auto suffix : { U"/archive.zip", U"/missing/sub/archive.zip" })
	{
		ZIPWriter writer{ link + suffix };
		REQUIRE(writer.add(U"empty", {}));
		REQUIRE(writer.close());
		ZIPReader saved{ directory + suffix };
		REQUIRE(saved);
		CHECK(saved.extractToBlob(U"empty"));
	}
}

TEST_CASE("ZIPDisk.ResourceInput")
{
	const auto path = Test::BinaryResourcePath();
	const Blob expected{ path };
	REQUIRE_FALSE(expected.isEmpty());
	MemoryWriter memory;
	ZIPWriter writer{ memory };
	REQUIRE(writer.addFile(U"resource.bin", path, ZIPCompression::Store));
	REQUIRE(writer.close());
	ZIPReader reader{ MemoryReader{ memory.extractBlob() } };
	REQUIRE(reader);
	const auto data = reader.extractToBlob(0);
	REQUIRE(data);
	CHECK(*data == expected);
}
