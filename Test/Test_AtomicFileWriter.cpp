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
# include <future>
# include <Siv3D/FileSystem/AtomicFileWriter.hpp>
# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Windows/Windows.hpp>
# elif SIV3D_PLATFORM(MACOS)
# include "WriterFaultInjection.hpp"
# endif

using s3d::detail::AtomicFileWriter;

static_assert(not std::is_copy_constructible_v<AtomicFileWriter>);
static_assert(not std::is_copy_assignable_v<AtomicFileWriter>);

TEST_CASE("AtomicFileWriter.SeekAndCommit")
{
	const auto root = Test::OutputPath(U"atomic/seek/");
	const auto path = (root + U"保存.bin");
	REQUIRE(FileSystem::CreateDirectories(root));
	AtomicFileWriter file;
	IWriter& writer = file;
	CHECK_FALSE(file.cleanupError());
	CHECK_FALSE(writer.isOpen());
	CHECK_FALSE(file.commit());
	REQUIRE(file.open(path));
	REQUIRE(writer.isOpen());
	CHECK(writer.write(nullptr, 0) == 0);
	REQUIRE(writer.write("abcdef", 6) == 6);
	REQUIRE(writer.setPos(1));
	REQUIRE(writer.write("XY", 2) == 2);
	CHECK_FALSE(writer.setPos(-1));
	CHECK_FALSE(writer.setPos(7));
	CHECK(writer.getPos() == 3);
	CHECK(writer.size() == 6);
	REQUIRE(writer.setPos(writer.size()));
	REQUIRE(writer.write("!", 1) == 1);
	CHECK_FALSE(FileSystem::Exists(path));
	REQUIRE(file.commit());
	CHECK_FALSE(file.cleanupError());
	CHECK_FALSE(file.commit());
	CHECK_FALSE(writer.isOpen());
	const Blob original{ "aXYdef!", 7 };
	CHECK(Blob{ path } == original);

	CHECK_FALSE(file.open(path));
	CHECK(file.alreadyExists());
	REQUIRE(file.open(path, true));
	CHECK_FALSE(file.alreadyExists());
	CHECK(writer.size() == 0);
	REQUIRE(file.prepareCommit());
	CHECK_FALSE(writer.isOpen());
	CHECK(Blob{ path } == original);
	REQUIRE(file.commit());
	CHECK(FileSystem::IsFile(path));
	CHECK(FileSystem::FileSize(path) == 0);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);
}

TEST_CASE("AtomicFileWriter.CancelAndReopen")
{
	const auto root = Test::OutputPath(U"atomic/cancel/");
	const auto path = (root + U"existing.bin");
	const auto other = (root + U"other.bin");
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(path));
	for (const bool prepare : { false, true })
	{
		CAPTURE(prepare);
		{
			AtomicFileWriter file;
			REQUIRE(file.open(path, true));
			REQUIRE(file.write("new", 3) == 3);
			if (prepare)
			{
				REQUIRE(file.prepareCommit());
			}
			file.cancel();
			CHECK_FALSE(file.cleanupError());
			CHECK_FALSE(file.commit());
			CHECK(Blob{ path } == original);
			CHECK(FileSystem::DirectoryContents(root).size() == 1);

			REQUIRE(file.open(other));
			REQUIRE(file.write("discard", 7) == 7);
			REQUIRE(file.open(path, true));
			CHECK_FALSE(FileSystem::Exists(other));
			CHECK(file.getPos() == 0);
			REQUIRE(file.write("unfinished", 10) == 10);
			if (prepare)
			{
				REQUIRE(file.prepareCommit());
			}
		}
		CHECK(Blob{ path } == original);
		CHECK(FileSystem::DirectoryContents(root).size() == 1);
	}
}

TEST_CASE("AtomicFileWriter.CreateParents")
{
	const auto root = Test::OutputPath(U"atomic/parents/");
	const auto directory = (root + U"素材/sub/");
	const auto path = (directory + U"file.bin");
	REQUIRE_FALSE(FileSystem::Exists(root));
	AtomicFileWriter file;
	REQUIRE(file.open(path, true));
	REQUIRE(FileSystem::IsDirectory(directory));
	CHECK_FALSE(FileSystem::Exists(path));
	file.cancel();
	CHECK_FALSE(file.cleanupError());
	CHECK(FileSystem::IsDirectory(directory));
	CHECK(FileSystem::IsEmptyDirectory(directory));

	// A second writer can start using a new directory before the first writer cancels.
	const auto shared = (directory + U"shared/");
	REQUIRE(file.open(shared + U"discard.bin"));
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(shared + U"keep.bin"));
	file.cancel();
	CHECK_FALSE(file.cleanupError());
	CHECK(FileSystem::DirectoryContents(shared).size() == 1);
	CHECK(Blob{ shared + U"keep.bin" } == original);
}

TEST_CASE("AtomicFileWriter.CompetingCreators")
{
	const auto root = Test::OutputPath(U"atomic/race/sub/");
	const auto path = (root + U"new.bin");
	REQUIRE_FALSE(FileSystem::Exists(root));
	AtomicFileWriter first, second;
	auto opening = std::async(std::launch::async, [&] { return first.open(path); });
	REQUIRE(second.open(path));
	REQUIRE(opening.get());
	REQUIRE(first.write("first", 5) == 5);
	REQUIRE(second.write("second", 6) == 6);
	REQUIRE(first.prepareCommit());
	CHECK_FALSE(FileSystem::Exists(path));
	CHECK(FileSystem::DirectoryContents(root).size() == 2);
	REQUIRE(second.commit());
	CHECK_FALSE(first.commit());
	CHECK(first.alreadyExists());
	CHECK_FALSE(first.cleanupError());
	CHECK(Blob{ path } == Blob{ "second", 6 });
	CHECK(FileSystem::DirectoryContents(root).size() == 1);
}

TEST_CASE("AtomicFileWriter.CleanupError")
{
	for (const bool commit : { false, true })
	{
		CAPTURE(commit);
		const auto root = Test::OutputPath(commit ? U"atomic/cleanup/commit/" : U"atomic/cleanup/cancel/");
		const auto path = (root + U"target.bin");
		REQUIRE(FileSystem::CreateDirectories(root));
		AtomicFileWriter file;
		REQUIRE(file.open(path));
		REQUIRE(file.prepareCommit());

		// Force remove() to fail even with elevated privileges and without relying on file locks.
		const auto files = FileSystem::DirectoryContents(root);
		REQUIRE(files.size() == 1);
		const auto& temp = files.front();
		REQUIRE(FileSystem::Remove(temp));
		const auto marker = (temp + U"/marker");
		const Blob original{ "keep", 4 };
		REQUIRE(original.save(marker));
		REQUIRE(original.save(path));

		if (commit)
		{
			REQUIRE_FALSE(file.commit());
		}
		else
		{
			file.cancel();
			CHECK_FALSE(file.alreadyExists());
		}

		const auto error = file.cleanupError();
		const bool existed = file.alreadyExists();
		REQUIRE(error);
		CHECK(Blob{ path } == original);
		CHECK(Blob{ marker } == original);
		REQUIRE(FileSystem::Remove(marker));
		file.cancel();
		CHECK(file.cleanupError() == error);
		CHECK(file.alreadyExists() == existed);
		CHECK(FileSystem::IsDirectory(temp));
		CHECK_FALSE(file.open(path));
		CHECK(file.alreadyExists());
		CHECK_FALSE(file.cleanupError());
		REQUIRE(file.open(path, true));
		file.cancel();
		CHECK_FALSE(file.cleanupError());
		CHECK(Blob{ path } == original);
	}
}

TEST_CASE("AtomicFileWriter.FailedWrite")
{
	const auto root = Test::OutputPath(U"atomic/failed/");
	const auto path = (root + U"keep.bin");
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(path));
	AtomicFileWriter file;
	REQUIRE(file.open(path, true));
	REQUIRE(file.write("partial", 7) == 7);
	CHECK(file.write(nullptr, 1) == 0);
	CHECK(file.write("ignored", 7) == 0);
	CHECK_FALSE(file.setPos(0));
	CHECK_FALSE(file.commit());
	CHECK_FALSE(file.alreadyExists());
	CHECK(Blob{ path } == original);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);

	REQUIRE(file.open(path, true));
	REQUIRE(file.write("partial", 7) == 7);
	REQUIRE(file.prepareCommit());
	CHECK(file.write("late", 4) == 0);
	CHECK_FALSE(file.commit());
	CHECK(Blob{ path } == original);
	CHECK(FileSystem::DirectoryContents(root).size() == 1);

	REQUIRE(file.open(path, true));
	REQUIRE(file.write("done", 4) == 4);
	REQUIRE(file.commit());
	CHECK(Blob{ path } == Blob{ "done", 4 });
}

TEST_CASE("AtomicFileWriter.InvalidDestinations")
{
	const auto root = Test::OutputPath(U"atomic/invalid/");
	REQUIRE(FileSystem::CreateDirectories(root));
	AtomicFileWriter file;
	CHECK_FALSE(file.open(U""));
	CHECK_FALSE(file.open(root));
	CHECK_FALSE(file.open(root + U"."));
	CHECK_FALSE(file.open(root + U".."));
	REQUIRE_FALSE(file.open((root + U"missing/sub/"), true));
	REQUIRE_FALSE(file.open((root + U"missing/sub/file") + U'\0' + U"suffix"));
	REQUIRE_FALSE(file.open((root + U"missing/sub/") + static_cast<char32_t>(0xD800)));
# if not SIV3D_PLATFORM(WINDOWS)
	REQUIRE_FALSE(file.open(root + U"missing/../file"));
# endif
	CHECK_FALSE(file.commit());
	REQUIRE_FALSE(file.open(Test::BinaryResourcePath(), true));
	CHECK_FALSE(file.alreadyExists());
	CHECK(FileSystem::IsEmptyDirectory(root));
	CHECK_FALSE(file.open(Test::OutputPath(U"atomic/invalid"), true));
	CHECK(file.alreadyExists());
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(root + U"file"));
	CHECK_FALSE(file.open(root + U"file/sub/path", true));
	CHECK_FALSE(file.alreadyExists());
	CHECK(Blob{ root + U"file" } == original);
}

TEST_CASE("AtomicFileWriter.ResolveLinkedParentOnce")
{
	const auto root = Test::OutputPath(U"atomic/linked-parent/");
	const auto first = (root + U"保存先/");
	const auto second = (root + U"other/");
	const auto link = (root + U"alias");
	const auto path = (link + U"/sub/file.bin");
	const Blob original{ "keep", 4 };
	REQUIRE(FileSystem::CreateDirectories(first));
	REQUIRE(original.save(second + U"sub/file.bin"));
	const auto alias = FileSystem::NativePath(link);
	const auto connect = [&](const FilePath& directory)
	{
# if SIV3D_PLATFORM(WINDOWS)
		Test::CreateJunction(alias, directory);
# else
		std::filesystem::create_directory_symlink(FileSystem::NativePath(directory), alias);
# endif
	};
	const auto disconnect = [&]
	{
# if SIV3D_PLATFORM(WINDOWS)
		return (::RemoveDirectoryW(alias.c_str()) != 0);
# else
		std::error_code error;
		return std::filesystem::remove(alias, error);
# endif
	};
	const ScopeExit unlink{ [&] { disconnect(); } };
	connect(first);
	AtomicFileWriter file;
	REQUIRE(file.open(path));
	REQUIRE(file.write("new", 3) == 3);
	REQUIRE(file.prepareCommit());
	REQUIRE(disconnect());
	connect(second);
	REQUIRE(file.commit());
	CHECK(Blob{ first + U"sub/file.bin" } == Blob{ "new", 3 });
	CHECK(Blob{ path } == original);

	CHECK_FALSE(file.open(path));
	CHECK(file.alreadyExists());
	REQUIRE(file.open(path, true));
	REQUIRE(file.write("discard", 7) == 7);
	REQUIRE(disconnect());
	connect(first);
	file.cancel();
	CHECK_FALSE(file.cleanupError());
	CHECK(Blob{ second + U"sub/file.bin" } == original);
	CHECK(FileSystem::DirectoryContents(second + U"sub/").size() == 1);

	REQUIRE(file.open(path, true));
	REQUIRE(file.write("updated", 7) == 7);
	REQUIRE(file.commit());
	CHECK(Blob{ first + U"sub/file.bin" } == Blob{ "updated", 7 });
	CHECK(FileSystem::DirectoryContents(first + U"sub/").size() == 1);
}

TEST_CASE("AtomicFileWriter.RejectLinkedFile")
{
	const auto root = Test::OutputPath(U"atomic/symlink/");
	const auto path = (root + U"original");
	const auto link = (root + U"link");
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(path));
	const auto alias = FileSystem::NativePath(link);
	std::error_code error;
	std::filesystem::create_symlink(FileSystem::NativePath(path), alias, error);
# if SIV3D_PLATFORM(WINDOWS)
	if (error.value() == ERROR_PRIVILEGE_NOT_HELD)
	{
		SKIP("Creating symbolic links requires Developer Mode or the corresponding privilege.");
	}
# endif
	REQUIRE_FALSE(error);
	const ScopeExit unlink{ [&]() { std::filesystem::remove(alias, error); } };
	AtomicFileWriter file;
	CHECK_FALSE(file.open(link, true));
	CHECK(file.alreadyExists());
	CHECK(std::filesystem::is_symlink(alias));
	CHECK(Blob{ path } == original);
}

# if not SIV3D_PLATFORM(WINDOWS)

TEST_CASE("AtomicFileWriter.ResolveParentBeforeDotDot")
{
	const auto root = Test::OutputPath(U"atomic/relative-links/");
	REQUIRE(FileSystem::CreateDirectories(root + U"real/sub/"));
	std::filesystem::create_directory_symlink("real/sub", FileSystem::NativePath(root + U"alias"));
	std::filesystem::create_directory_symlink("missing", FileSystem::NativePath(root + U"broken"));
	std::filesystem::create_directory_symlink("loop", FileSystem::NativePath(root + U"loop"));
	AtomicFileWriter file;
	CHECK_FALSE(file.open(root + U"broken/sub/file"));
	CHECK_FALSE(file.open(root + U"loop/sub/file"));
	CHECK_FALSE(file.open(root + U"alias/missing/../file"));
	CHECK_FALSE(FileSystem::Exists(root + U"missing"));
	CHECK(FileSystem::IsEmptyDirectory(root + U"real/sub/"));

	REQUIRE(file.open(root + U"alias/../file"));
	REQUIRE(file.commit());
	CHECK(FileSystem::IsFile(root + U"real/file"));
	CHECK_FALSE(FileSystem::Exists(root + U"file"));
}

# endif

# if SIV3D_PLATFORM(MACOS)

// Run explicitly with tools/testing/run-binary-writer-checks.sh.
TEST_CASE("WriterFaults.AtomicFileWriter", "[.writer-errors]")
{
	Test::WriterFaultInjection fault;
	REQUIRE(fault.arm);
	REQUIRE(fault.hits);
	const auto root = Test::OutputPath(U"atomic/injected/");
	const auto path = (root + U"existing.bin");
	const Blob original{ "keep", 4 };
	REQUIRE(original.save(path));
	AtomicFileWriter file;
	for (const int32 kind : { 1, 2, 3, 4 }) // Failed write, short write, flush, close.
	{
		CAPTURE(kind);
		REQUIRE(file.open(path, true));
		const auto files = FileSystem::DirectoryContents(root);
		REQUIRE(files.size() == 2);
		const auto& temp = ((files[0] == path) ? files[1] : files[0]);
		fault.arm(temp.toUTF8().c_str(), kind);
		const auto written = file.write("data", 4);
		CHECK(written == ((kind == 1) ? 0 : (kind == 2) ? 2 : 4));
		CHECK_FALSE(file.prepareCommit());
		CHECK(fault.hits() == 1);
		CHECK_FALSE(file.commit());
		CHECK_FALSE(file.isOpen());
		CHECK_FALSE(file.alreadyExists());
		CHECK(Blob{ path } == original);
		CHECK(FileSystem::DirectoryContents(root).size() == 1);
	}
}

# endif
