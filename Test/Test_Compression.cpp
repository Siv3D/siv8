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

# if SIV3D_PLATFORM(WINDOWS)
# include <Siv3D/Windows/Windows.hpp>
# endif

TEST_CASE("Compression.ZstdFrame")
{
	// Zstandard 1.5.7, level 11, content checksum enabled.
	uint8 frame[] = {
		0x28, 0xB5, 0x2F, 0xFD, 0x24, 0x78, 0x65, 0x00, 0x00, 0x28,
		0x53, 0x69, 0x76, 0x33, 0x44, 0x01, 0x00, 0x10, 0x69, 0xD1,
		0x02, 0x4B, 0x13, 0xFC, 0xE2
	};
	Blob expected;
	for (int32 i = 0; i < 24; ++i)
	{
		expected.append("Siv3D", 5);
	}

	Blob decoded;
	REQUIRE(Compression::Decompress(frame, sizeof(frame), decoded));
	CHECK(decoded == expected);

	frame[sizeof(frame) - 1] ^= 1;
	CHECK_FALSE(Compression::Decompress(frame, sizeof(frame), decoded));
	CHECK(decoded.isEmpty());
}

TEST_CASE("Compression.RoundTrip")
{
	const Blob emptyFrame = Compression::Compress(Blob{});
	REQUIRE_FALSE(emptyFrame.isEmpty());
	Blob decoded;
	REQUIRE(Compression::Decompress(emptyFrame, decoded));
	CHECK(decoded.isEmpty());

	Blob input(4096);
	for (size_t i = 0; i < input.size(); ++i)
	{
		input[i] = static_cast<Byte>(i & 0xFF);
	}

	for (const int32 level : { Compression::MinLevel, Compression::DefaultLevel, Compression::MaxLevel })
	{
		CAPTURE(level);
		CHECK(Compression::Decompress(Compression::Compress(input, level)) == input);
	}
}

TEST_CASE("Compression.MultithreadedFile")
{
	// Cross the 2 MiB job boundary at level 1.
	Blob input(2 * 1024 * 1024 + 17);
	input[0] = Byte{ 1 };
	input[input.size() - 1] = Byte{ 2 };

	const FilePath path = Test::OutputPath(U"compression/threaded.zstd");
	REQUIRE(Compression::CompressToFile(input, path, Compression::MinLevel, 2));
	CHECK(Compression::DecompressFile(path) == input);
}

# if SIV3D_PLATFORM(WINDOWS)

TEST_CASE("Compression.LockedInput")
{
	const ScopedLogSilencer silence;
	const auto source = Test::OutputPath(U"compression/locked.zstd");
	const auto output = Test::OutputPath(U"compression/result.bin");

	// Keep the last byte in a later input chunk for both compression and decompression.
	Blob data(192 * 1024);
	DefaultRNG rng{ uint64{ 12345 } };
	for (auto& byte : data)
	{
		byte = static_cast<Byte>(rng() & 0xFF);
	}
	const Blob frame = Compression::Compress(data, Compression::MinLevel);
	REQUIRE(frame.size() > 128u * 1024);
	REQUIRE(frame.save(source));

	const HANDLE handle = ::CreateFileW(source.toWstr().c_str(), (GENERIC_READ | GENERIC_WRITE),
		(FILE_SHARE_READ | FILE_SHARE_WRITE), nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	REQUIRE(handle != INVALID_HANDLE_VALUE);
	const ScopeExit close{ [handle] { ::CloseHandle(handle); } };
	OVERLAPPED lock{};
	lock.Offset = static_cast<DWORD>(frame.size() - 1);
	REQUIRE(::LockFileEx(handle, (LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY), 0, 1, 0, &lock));

	Blob result;
	CHECK_FALSE(Compression::CompressFile(source, result, Compression::MinLevel));
	CHECK(result.isEmpty());
	CHECK_FALSE(Compression::DecompressFile(source, result));
	CHECK(result.isEmpty());
	CHECK_FALSE(Compression::CompressFileToFile(source, output, Compression::MinLevel));
	CHECK_FALSE(Compression::DecompressFileToFile(source, output));

	REQUIRE(::UnlockFileEx(handle, 0, 1, 0, &lock));
	REQUIRE(Compression::CompressFileToFile(source, output, Compression::MinLevel));
	CHECK(Compression::DecompressFile(output) == frame);
	REQUIRE(Compression::DecompressFileToFile(source, output));
	CHECK(Blob{ output } == data);
}

# endif

# if SIV3D_RUN_HEAVY_TEST

[[nodiscard]]
static Blob MakeRandomBlob(size_t size)
{
	Array<Byte> bytes(size);

	for (auto& byte : bytes)
	{
		byte = Byte(Random('A', 'Z'));
	}

	return Blob{ bytes };
}

TEST_CASE("Compression")
{
	constexpr int32 nThreads = 8;

	const Blob original_empty = MakeRandomBlob(0); // 0 B
	const Blob original_tiny = MakeRandomBlob(7); // 7 B
	const Blob original_small = MakeRandomBlob(1024 + 111); // 1 KB
	const Blob original_medium = MakeRandomBlob(1024 * 320 + 333); // 320 KB
	const Blob original_large = MakeRandomBlob(1024 * 1024 * 2 + 555); // 2 MB

	const Blob compressed_empty = Compression::Compress(original_empty);
	const Blob compressed_tiny = Compression::Compress(original_tiny);
	const Blob compressed_small = Compression::Compress(original_small);
	const Blob compressed_medium = Compression::Compress(original_medium);
	const Blob compressed_large = Compression::Compress(original_large);

	original_empty.save(Test::OutputPath(U"compression/original_empty.bin"));
	original_tiny.save(Test::OutputPath(U"compression/original_tiny.bin"));
	original_small.save(Test::OutputPath(U"compression/original_small.bin"));
	original_medium.save(Test::OutputPath(U"compression/original_medium.bin"));
	original_large.save(Test::OutputPath(U"compression/original_large.bin"));

	SECTION("Compress")
	{
		CHECK((original_empty) == (Compression::Decompress(compressed_empty)));
		CHECK((original_tiny) == (Compression::Decompress(compressed_tiny)));
		CHECK((original_small) == (Compression::Decompress(compressed_small)));
		CHECK((original_medium) == (Compression::Decompress(compressed_medium)));
		CHECK((original_large) == (Compression::Decompress(compressed_large)));
	}

	SECTION("CompressFile")
	{
		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_empty.bin"));
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_empty) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_tiny.bin"));
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_tiny) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_small.bin"));
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_small) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_medium.bin"));
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_medium) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_large.bin"));
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("CompressToFile")
	{
		{
			CHECK(Compression::CompressToFile(original_empty, Test::OutputPath(U"compression/original_empty.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_empty.bin.zstd") });
			CHECK((original_empty) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_tiny, Test::OutputPath(U"compression/original_tiny.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_tiny.bin.zstd") });
			CHECK((original_tiny) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_small, Test::OutputPath(U"compression/original_small.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_small.bin.zstd") });
			CHECK((original_small) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_medium, Test::OutputPath(U"compression/original_medium.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_medium.bin.zstd") });
			CHECK((original_medium) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_large, Test::OutputPath(U"compression/original_large.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_large.bin.zstd") });
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("CompressFileToFile")
	{
		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_empty.bin"), Test::OutputPath(U"compression/original_empty.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_empty.bin.zstd") });
			CHECK((original_empty) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_tiny.bin"), Test::OutputPath(U"compression/original_tiny.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_tiny.bin.zstd") });
			CHECK((original_tiny) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_small.bin"), Test::OutputPath(U"compression/original_small.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_small.bin.zstd") });
			CHECK((original_small) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_medium.bin"), Test::OutputPath(U"compression/original_medium.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_medium.bin.zstd") });
			CHECK((original_medium) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_large.bin"), Test::OutputPath(U"compression/original_large.bin.zstd")));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_large.bin.zstd") });
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("CompressFile nThreads = 8")
	{
		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_empty.bin"), Compression::DefaultLevel, nThreads);
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_empty) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_small.bin"), Compression::DefaultLevel, nThreads);
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_small) == (decompressed));
		}

		{
			const Blob compressed = Compression::CompressFile(Test::OutputPath(U"compression/original_large.bin"), Compression::DefaultLevel, nThreads);
			const Blob decompressed = Compression::Decompress(compressed);
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("CompressToFile nThreads = 8")
	{
		{
			CHECK(Compression::CompressToFile(original_empty, Test::OutputPath(U"compression/original_empty.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_empty.bin.zstd") });
			CHECK((original_empty) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_small, Test::OutputPath(U"compression/original_small.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_small.bin.zstd") });
			CHECK((original_small) == (decompressed));
		}

		{
			CHECK(Compression::CompressToFile(original_large, Test::OutputPath(U"compression/original_large.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_large.bin.zstd") });
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("CompressFileToFile nThreads = 8")
	{
		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_empty.bin"), Test::OutputPath(U"compression/original_empty.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_empty.bin.zstd") });
			CHECK((original_empty) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_small.bin"), Test::OutputPath(U"compression/original_small.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_small.bin.zstd") });
			CHECK((original_small) == (decompressed));
		}

		{
			CHECK(Compression::CompressFileToFile(Test::OutputPath(U"compression/original_large.bin"), Test::OutputPath(U"compression/original_large.bin.zstd"), Compression::DefaultLevel, nThreads));
			const Blob decompressed = Compression::Decompress(Blob{ Test::OutputPath(U"compression/original_large.bin.zstd") });
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("DecompressFile")
	{
		compressed_empty.save(Test::OutputPath(U"compression/original_empty.bin.zstd"));
		compressed_tiny.save(Test::OutputPath(U"compression/original_tiny.bin.zstd"));
		compressed_small.save(Test::OutputPath(U"compression/original_small.bin.zstd"));
		compressed_medium.save(Test::OutputPath(U"compression/original_medium.bin.zstd"));
		compressed_large.save(Test::OutputPath(U"compression/original_large.bin.zstd"));

		{
			Blob decompressed;
			CHECK(Compression::DecompressFile(Test::OutputPath(U"compression/original_empty.bin.zstd"), decompressed));
			CHECK((original_empty) == (decompressed));
		}

		{
			Blob decompressed;
			CHECK(Compression::DecompressFile(Test::OutputPath(U"compression/original_tiny.bin.zstd"), decompressed));
			CHECK((original_tiny) == (decompressed));
		}

		{
			Blob decompressed;
			CHECK(Compression::DecompressFile(Test::OutputPath(U"compression/original_small.bin.zstd"), decompressed));
			CHECK((original_small) == (decompressed));
		}

		{
			Blob decompressed;
			CHECK(Compression::DecompressFile(Test::OutputPath(U"compression/original_medium.bin.zstd"), decompressed));
			CHECK((original_medium) == (decompressed));
		}

		{
			Blob decompressed;
			CHECK(Compression::DecompressFile(Test::OutputPath(U"compression/original_large.bin.zstd"), decompressed));
			CHECK((original_large) == (decompressed));
		}
	}

	SECTION("DecompressToFile")
	{
		{
			CHECK(Compression::DecompressToFile(compressed_empty, Test::OutputPath(U"compression/original_empty.out")));
			CHECK(original_empty == Blob{ Test::OutputPath(U"compression/original_empty.out") });
		}

		{
			CHECK(Compression::DecompressToFile(compressed_tiny, Test::OutputPath(U"compression/original_tiny.out")));
			CHECK(original_tiny == Blob{ Test::OutputPath(U"compression/original_tiny.out") });
		}

		{
			CHECK(Compression::DecompressToFile(compressed_small, Test::OutputPath(U"compression/original_small.out")));
			CHECK(original_small == Blob{ Test::OutputPath(U"compression/original_small.out") });
		}

		{
			CHECK(Compression::DecompressToFile(compressed_medium, Test::OutputPath(U"compression/original_medium.out")));
			CHECK(original_medium == Blob{ Test::OutputPath(U"compression/original_medium.out") });
		}

		{
			CHECK(Compression::DecompressToFile(compressed_large, Test::OutputPath(U"compression/original_large.out")));
			CHECK(original_large == Blob{ Test::OutputPath(U"compression/original_large.out") });
		}
	}

	SECTION("DecompressFileToFile")
	{
		compressed_empty.save(Test::OutputPath(U"compression/original_empty.bin.zstd"));
		compressed_tiny.save(Test::OutputPath(U"compression/original_tiny.bin.zstd"));
		compressed_small.save(Test::OutputPath(U"compression/original_small.bin.zstd"));
		compressed_medium.save(Test::OutputPath(U"compression/original_medium.bin.zstd"));
		compressed_large.save(Test::OutputPath(U"compression/original_large.bin.zstd"));

		{
			CHECK(Compression::DecompressFileToFile(Test::OutputPath(U"compression/original_empty.bin.zstd"), Test::OutputPath(U"compression/original_empty.out")));
			CHECK(original_empty == Blob{ Test::OutputPath(U"compression/original_empty.out") });
		}

		{
			CHECK(Compression::DecompressFileToFile(Test::OutputPath(U"compression/original_tiny.bin.zstd"), Test::OutputPath(U"compression/original_tiny.out")));
			CHECK(original_tiny == Blob{ Test::OutputPath(U"compression/original_tiny.out") });
		}

		{
			CHECK(Compression::DecompressFileToFile(Test::OutputPath(U"compression/original_small.bin.zstd"), Test::OutputPath(U"compression/original_small.out")));
			CHECK(original_small == Blob{ Test::OutputPath(U"compression/original_small.out") });
		}

		{
			CHECK(Compression::DecompressFileToFile(Test::OutputPath(U"compression/original_medium.bin.zstd"), Test::OutputPath(U"compression/original_medium.out")));
			CHECK(original_medium == Blob{ Test::OutputPath(U"compression/original_medium.out") });
		}

		{
			CHECK(Compression::DecompressFileToFile(Test::OutputPath(U"compression/original_large.bin.zstd"), Test::OutputPath(U"compression/original_large.out")));
			CHECK(original_large == Blob{ Test::OutputPath(U"compression/original_large.out") });
		}
	}
}

# endif

# if SIV3D_RUN_BENCHMARK && SIV3D_RUN_HEAVY_TEST

TEST_CASE("Compression.Benchmark")
{
	const Blob original = MakeRandomBlob(1024 * 1024 * 64); // 64 MB
	const ScopedLogSilencer logSilencer;
	const FilePath outputPath = Test::OutputPath(U"compression/original_large.out");

	Console << U"\n----------------";
	{
		Console << U"Compression::CompressToFile(nThreads = 0)";
		MillisecClock clock;
		Compression::CompressToFile(original, outputPath);
		Console << U"| {} ms"_fmt(clock.ms());
	}

	{
		Console << U"Compression::CompressToFile(nThreads = 2)";
		MillisecClock clock;
		Compression::CompressToFile(original, outputPath, Compression::DefaultLevel, 2);
		Console << U"| {} ms"_fmt(clock.ms());
	}

	{
		Console << U"Compression::CompressToFile(nThreads = 4)";
		MillisecClock clock;
		Compression::CompressToFile(original, outputPath, Compression::DefaultLevel, 4);
		Console << U"| {} ms"_fmt(clock.ms());
	}
	Console << U"----------------\n";
}

# endif
