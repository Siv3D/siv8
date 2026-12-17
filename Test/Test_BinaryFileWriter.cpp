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

# if SIV3D_PLATFORM(MACOS)
# include <dlfcn.h>

namespace
{
	struct WriterFaultInjection
	{
		using Arm = void (*)(const char*, int);
		using Hits = int (*)();
		Arm arm = reinterpret_cast<Arm>(::dlsym(RTLD_DEFAULT, "Siv3DWriterCheckArm"));
		Hits hits = reinterpret_cast<Hits>(::dlsym(RTLD_DEFAULT, "Siv3DWriterCheckHits"));

		~WriterFaultInjection()
		{
			if (arm) { arm("", 0); }
		}
	};
}

// Run explicitly with tools/testing/run-binary-writer-checks.sh.
TEST_CASE("BinaryFileWriter.injected_write_and_flush_errors", "[.writer-errors]")
{
	WriterFaultInjection fault;
	REQUIRE(fault.arm);
	REQUIRE(fault.hits);
	const auto path = Test::OutputPath(U"binarywriter/injected-write.bin");
	const auto utf8Path = path.toUTF8();
	const Blob large{ size_t{ 16384 } };
	for (const int kind : { 1, 2, 3 }) // failed write, short write, failed stdio flush
	{
		for (const bool automatic : { false, true })
		{
			CAPTURE(kind, automatic);
			BinaryFileWriter writer{ path };
			REQUIRE(writer.isOpen());
			REQUIRE(writer.write("abcdef", 6) == 6);
			fault.arm(utf8Path.c_str(), kind);
			if (automatic)
			{
				CHECK(writer.write(large.data(), large.size()) == 0);
			}
			CHECK_FALSE(writer.flush());
			CHECK(fault.hits() == 1);
			CHECK(writer.hasError());
			CHECK(writer.write("ignored", 7) == 0);
			CHECK_FALSE(writer.setPos(0));
			CHECK(writer.seekToEnd() == -1);
			writer.clear(); // Clearing must not erase the error from this open session.
			CHECK_FALSE(writer.close());
			CHECK_FALSE(writer.isOpen());
			CHECK_FALSE(writer.flush());
			CHECK_FALSE(writer.close());
			CHECK_FALSE(writer.open(U""));
			CHECK(writer.hasError());
			CHECK_FALSE(writer.close());
			REQUIRE(writer.open(path));
			CHECK_FALSE(writer.hasError());
			REQUIRE(writer.write("ok", 2) == 2);
			CHECK(writer.close());
			CHECK((Blob{ path } == Blob{ "ok", 2 }));
		}
	}
	for (const int kind : { 1, 2 })
	{
		CAPTURE(kind);
		BinaryFileWriter writer{ path };
		REQUIRE(writer.isOpen());
		fault.arm(utf8Path.c_str(), kind);
		CHECK(writer.write(large.data(), large.size()) == ((kind == 1) ? 0 : 8192));
		CHECK_FALSE(writer.close());
		CHECK(fault.hits() == 1);
	}
	BinaryFileWriter direct{ path };
	REQUIRE(direct.isOpen());
	REQUIRE(direct.write(large.data(), large.size()) == 16384);
	fault.arm(utf8Path.c_str(), 3);
	CHECK_FALSE(direct.flush()); // The engine buffer is empty; stdio must still be flushed.
	CHECK(fault.hits() == 1);
	CHECK_FALSE(direct.close());
}

TEST_CASE("BinaryFileWriter.injected_close_errors_and_save", "[.writer-errors]")
{
	WriterFaultInjection fault;
	REQUIRE(fault.arm);
	REQUIRE(fault.hits);
	const auto path = Test::OutputPath(U"binarywriter/injected-save.bin");
	const auto utf8Path = path.toUTF8();
	BinaryFileWriter writer{ path };
	REQUIRE(writer.isOpen());
	REQUIRE(writer.write("abc", 3) == 3);
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(writer.close());
	CHECK(fault.hits() == 1);
	CHECK(writer.hasError());
	CHECK_FALSE(writer.isOpen());
	CHECK_FALSE(writer.close());
	CHECK_FALSE(writer.flush());
	REQUIRE(writer.open(path));
	CHECK(writer.close());
	for (const int kind : { 1, 2, 3, 4 })
	{
		for (const size_t size : { 1, 16, 16384 })
		{
			CAPTURE(kind, size);
			const Blob blob{ size };
			fault.arm(utf8Path.c_str(), kind);
			CHECK_FALSE(blob.save(path));
			CHECK(fault.hits() == 1);
			REQUIRE(blob.save(path));
			CHECK(Blob{ path } == blob);
		}
	}
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(Blob{}.save(path));
	CHECK(fault.hits() == 1);
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(CSV{}.save(path));
	CHECK(fault.hits() == 1);
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(INI{}.save(path));
	CHECK(fault.hits() == 1);
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(Compression::CompressToFile(Blob{}, path));
	CHECK(fault.hits() == 1);

	const Image image{ 4, 4, Palette::White };
	const auto checkImage = [&](const IImageEncoder& encoder)
	{
		CAPTURE(encoder.name());
		REQUIRE(encoder.save(image, path));
		fault.arm(utf8Path.c_str(), 4);
		CHECK_FALSE(encoder.save(image, path));
		CHECK(fault.hits() == 1);
	};
	checkImage(BMPEncoder{});
	checkImage(TGAEncoder{});
	checkImage(PNGEncoder{});
	checkImage(PPMEncoder{});
	checkImage(JPEGEncoder{});
	checkImage(BCnEncoder{});

	const Wave wave{ 4, Arg::sampleRate = 44100 };
	REQUIRE(WAVEncoder{}.save(wave, path));
	fault.arm(utf8Path.c_str(), 4);
	CHECK_FALSE(WAVEncoder{}.save(wave, path));
	CHECK(fault.hits() == 1);
}

TEST_CASE("BinaryFileWriter.injected_text_and_json_errors", "[.writer-errors]")
{
	WriterFaultInjection fault;
	REQUIRE(fault.arm);
	REQUIRE(fault.hits);
	const auto path = Test::OutputPath(U"binarywriter/injected-text.json");
	const auto utf8Path = path.toUTF8();
	const JSON json = JSON::Parse(U"{\"value\":123}");
	REQUIRE(json.isObject());
	for (const int kind : { 1, 2, 3, 4 }) // failed write, short write, flush, close
	{
		CAPTURE(kind);
		TextFileWriter writer{ path, TextEncoding::UTF8_NO_BOM };
		REQUIRE(writer.writeUTF8("abcdef"));
		fault.arm(utf8Path.c_str(), kind);
		if (kind != 4)
		{
			CHECK_FALSE(writer.flush());
			CHECK(writer.hasError());
			CHECK_FALSE(writer.writeln(U"ignored"));
			CHECK_FALSE(writer.clear());
		}
		CHECK_FALSE(writer.close());
		CHECK(fault.hits() == 1);
		CHECK(writer.hasError());
		CHECK_FALSE(writer.close());
		CHECK_FALSE(writer.open(U""));
		CHECK(writer.hasError());
		REQUIRE(writer.open(path));
		CHECK_FALSE(writer.hasError());
		REQUIRE(writer.close());

		if (kind <= 2)
		{
			REQUIRE(writer.open(path, TextEncoding::UTF8_NO_BOM));
			fault.arm(utf8Path.c_str(), kind);
			CHECK_FALSE(writer.writeUTF8(std::string(16384, 'x')));
			CHECK(fault.hits() == 1);
			CHECK(writer.hasError());
			CHECK_FALSE(writer.close());
		}

		fault.arm(utf8Path.c_str(), kind);
		CHECK_FALSE(json.save(path));
		CHECK(fault.hits() == 1);
		fault.arm(utf8Path.c_str(), kind);
		CHECK_FALSE(json.saveMinified(path));
		CHECK(fault.hits() == 1);
	}
}

# endif

TEST_CASE("BinaryFileWriter.flush_and_close_results")
{
	BinaryFileWriter writer;
	CHECK_FALSE(writer.hasError());
	CHECK(writer.flush());
	CHECK(writer.close());
	const auto path = Test::OutputPath(U"binarywriter/flush-close.bin");
	for (const size_t size : { 0, 1, 8192, 8193, 32768 })
	{
		CAPTURE(size);
		Blob data{ size };
		for (size_t i = 0; i < size; ++i) { data[i] = static_cast<Byte>(i % 251); }
		REQUIRE(writer.open(path));
		REQUIRE(writer.write(data.data(), size) == static_cast<int64>(size));
		CHECK(writer.flush());
		CHECK(writer.flush());
		CHECK(writer.close());
		CHECK_FALSE(writer.hasError());
		CHECK_FALSE(writer.isOpen());
		CHECK(writer.path().isEmpty());
		CHECK(writer.close());
		CHECK(writer.flush());
		CHECK(Blob{ path } == data);
	}
}

TEST_CASE("BinaryFileWriter.buffered_overwrite_append_and_clear")
{
	const auto path = Test::OutputPath(U"binarywriter/overwrite.bin");
	BinaryFileWriter writer{ path };
	REQUIRE(writer.isOpen());
	REQUIRE(writer.write("abcdef", 6) == 6);
	REQUIRE(writer.setPos(2));
	REQUIRE(writer.write("XY", 2) == 2);
	CHECK(writer.getPos() == 4);
	CHECK(writer.size() == 6);
	CHECK_FALSE(writer.setPos(7));
	CHECK(writer.getPos() == 4);
	REQUIRE(writer.seekToEnd() == 6);
	REQUIRE(writer.write("!", 1) == 1);
	REQUIRE(writer.close());
	CHECK((Blob{ path } == Blob{ "abXYef!", 7 }));
	REQUIRE(writer.open(path, FileWriteMode::Append));
	CHECK(writer.getPos() == 7);
	CHECK(writer.size() == 7);
	REQUIRE(writer.setPos(6));
	REQUIRE(writer.write("gh", 2) == 2); // overwrite and extend in one write
	CHECK(writer.getPos() == 8);
	CHECK(writer.size() == 8);
	REQUIRE(writer.flush());
	CHECK(writer.size() == 8);
	REQUIRE(writer.close());
	CHECK((Blob{ path } == Blob{ "abXYefgh", 8 }));
	REQUIRE(writer.open(path, FileWriteMode::Append));
	REQUIRE(writer.write("discard", 7) == 7);
	writer.clear();
	CHECK(writer.size() == 0);
	CHECK(writer.getPos() == 0);
	REQUIRE(writer.write("new", 3) == 3);
	REQUIRE(writer.close());
	CHECK((Blob{ path } == Blob{ "new", 3 }));
}

TEST_CASE("BinaryFileWriter.reopen_move_and_invalid_path")
{
	const FilePath path = Test::OutputPath(U"binarywriter/lifetime.bin");
	const FilePath other = Test::OutputPath(U"binarywriter/other.bin");
	BinaryFileWriter writer;
	CHECK_FALSE(writer.setPos(0));
	REQUIRE(writer.open(path));
	REQUIRE(writer.write("abc", 3) == 3);
	REQUIRE(writer.open(writer.path(), FileWriteMode::Append));
	REQUIRE(writer.write("d", 1) == 1);
	BinaryFileWriter moved{ std::move(writer) };
	CHECK_FALSE(writer);
	CHECK(writer.path().isEmpty());
	CHECK(writer.size() == 0);
	CHECK(writer.getPos() == 0);
	CHECK_FALSE(writer.setPos(0));
	CHECK(writer.write("x", 1) == 0);
	CHECK(writer.flush());
	CHECK(writer.close());
	REQUIRE(writer.open(other));
	REQUIRE(writer.write("x", 1) == 1);
	writer = std::move(moved);
	CHECK_FALSE(moved.isOpen());
	CHECK(writer.getPos() == 4);
	CHECK((Blob{ other } == Blob{ "x", 1 }));

	FilePath invalid = path;
	invalid.push_back(U'\0');
	invalid += U".bak";
	CHECK_FALSE(writer.open(invalid));
	CHECK_FALSE(writer.isOpen());
	CHECK_FALSE(writer.setPos(0));
	CHECK((Blob{ path } == Blob{ "abcd", 4 }));
}

TEST_CASE("BinaryFileWriter.mixed_buffered_and_direct")
{
	const FilePath path = Test::OutputPath(U"binarywriter/mixed.bin");
	BinaryFileWriter writer{ path };
	REQUIRE(writer.isOpen());
	Blob expected;
	for (const size_t n : { 8191, 2, 8190, 4, 16384, 8192, 1 })
	{
		Blob block{ n };
		std::ranges::fill(block, static_cast<Byte>(expected.size() % 251));
		REQUIRE(writer.write(block.data(), n) == static_cast<int64>(n));
		expected.append(block.data(), n);
		CHECK(writer.getPos() == static_cast<int64>(expected.size()));
		CHECK(writer.size() == writer.getPos());
	}
	REQUIRE(writer.close());
	CHECK(Blob{ path } == expected);
}

TEST_CASE("BinaryFileWriter.constructor")
{
	{
		const FilePath path{ Test::OutputPath(U"binarywriter/test.bin") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer{ path };
			CHECK(writer.isOpen());
		}
		CHECK(FileSystem::Exists(path));
		FileSystem::Remove(path);
	}

	{
		const FilePath path{ Test::OutputPath(U"binarywriter/.test") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer{ path };
			CHECK(writer.isOpen());
		}
		CHECK(FileSystem::Exists(path));
		FileSystem::Remove(path);
	}

	{
		const FilePath path{ Test::OutputPath(U"binarywriter/test/") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer{ path };
			CHECK(not writer.isOpen());
		}
		CHECK(not FileSystem::Exists(path));
	}
}

TEST_CASE("BinaryFileWriter.open")
{
	{
		const FilePath path{ Test::OutputPath(U"binarywriter/test.bin") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer;
			CHECK(writer.open(path));
			CHECK(writer.isOpen());
		}
		CHECK(FileSystem::Exists(path));
		FileSystem::Remove(path);
	}

	{
		const FilePath path{ Test::OutputPath(U"binarywriter/.test") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer;
			CHECK(writer.open(path));
			CHECK(writer.isOpen());
		}
		CHECK(FileSystem::Exists(path));
		FileSystem::Remove(path);
	}

	{
		const FilePath path{ Test::OutputPath(U"binarywriter/test/") };
		CHECK(not FileSystem::Exists(path));
		{
			BinaryFileWriter writer;
			CHECK(not writer.open(path));
			CHECK(not writer.isOpen());
		}
		CHECK(not FileSystem::Exists(path));
	}
}
