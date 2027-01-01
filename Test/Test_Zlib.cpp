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

namespace
{
	template <class Input, class Integer>
	concept CanCompressWithInteger = requires(Input& input, Integer n) { Zlib::Compress(input, n); };

	static_assert(not CanCompressWithInteger<Byte[3], int32>);
	static_assert(not CanCompressWithInteger<const Byte[3], size_t>);
	static_assert(CanCompressWithInteger<const Byte*, size_t>);

	[[nodiscard]]
	Blob MakeZlibInput(const size_t size)
	{
		Blob input(size);
		DefaultRNG rng{ uint64{ 12345 } };
		for (auto& byte : input)
		{
			byte = static_cast<Byte>(rng() & 0xFF);
		}
		return input;
	}
}

TEST_CASE("Zlib.Compatibility")
{
	// Siv3D v0.6.16 macOS SDK, Zlib::Compress("Siv3D v0.6.16", 13).
	constexpr uint8 legacy[] = {
		0x78, 0x9C, 0x0B, 0xCE, 0x2C, 0x33, 0x76, 0x51, 0x28, 0x33, 0xD0,
		0x33, 0xD3, 0x33, 0x34, 0x03, 0x00, 0x1A, 0xDE, 0x03, 0x69
	};
	CHECK(Zlib::Decompress(legacy, sizeof(legacy)) == Blob{ "Siv3D v0.6.16", 13 });

	// Python zlib.compress(b"Siv3D").
	constexpr uint8 python[] = {
		0x78, 0x9C, 0x0B, 0xCE, 0x2C, 0x33, 0x76, 0x01, 0x00, 0x05, 0x54, 0x01, 0xAA
	};
	Blob dst;
	REQUIRE(Zlib::Decompress(std::as_bytes(std::span{ python }), dst, { .maxOutputBytes = 5 }));
	CHECK(dst == Blob{ "Siv3D", 5 });
	CHECK_FALSE(Zlib::Decompress(python, sizeof(python), dst, { .maxOutputBytes = 4 }));
	CHECK(dst.isEmpty());
}

TEST_CASE("Zlib.RoundTrip")
{
	Blob dst(20);
	const Blob empty = Zlib::Compress(nullptr, 0);
	REQUIRE_FALSE(empty.isEmpty());
	REQUIRE(Zlib::Decompress(empty, dst, { .maxOutputBytes = 0 }));
	CHECK(dst.isEmpty());

	const Blob input = MakeZlibInput(128 * 1024);
	Blob compressed;
	for (const int32 level : { Zlib::MinCompressionLevel, Zlib::DefaultCompressionLevel, Zlib::MaxCompressionLevel })
	{
		CAPTURE(level);
		REQUIRE(Zlib::Compress(input, compressed, level));
		REQUIRE(Zlib::Decompress(compressed, dst, { .maxOutputBytes = input.size() }));
		CHECK(dst == input);
		CHECK_FALSE(Zlib::Decompress(compressed, dst, { .maxOutputBytes = (input.size() - 1) }));
		CHECK(dst.isEmpty());
	}

	const Blob zeros(256 * 1024);
	CHECK(Zlib::Decompress(Zlib::Compress(zeros)) == zeros);
	const std::span<const Byte> slice = std::span{ input }.subspan(13, 79);
	CHECK(Zlib::Decompress(Zlib::Compress(slice)) == Blob{ slice });
}

TEST_CASE("Zlib.ByteArray")
{
	const Byte raw[]{ Byte{ 1 }, Byte{ 2 }, Byte{ 3 } };
	const Blob whole{ raw, sizeof(raw) };
	const Blob prefix{ raw, 2 };
	CHECK(Zlib::Decompress(Zlib::Compress(raw)) == whole);
	CHECK(Zlib::Decompress(Zlib::Compress(std::span{ raw }, 2)) == whole);
	CHECK(Zlib::Decompress(Zlib::Compress(std::span{ raw }.first(2))) == prefix);
	CHECK(Zlib::Decompress(Zlib::Compress(raw, 2, 9)) == prefix);
	CHECK_FALSE(Zlib::Compress(raw, 0, 9).isEmpty());
	CHECK(Zlib::Compress(raw, -1, 9).isEmpty());
	CHECK(Zlib::Compress(raw, 4, 9).isEmpty());

	Blob dst;
	REQUIRE(Zlib::Compress(raw, dst, 9));
	CHECK(Zlib::Decompress(dst) == whole);
	REQUIRE(Zlib::Compress(raw, 2, dst));
	CHECK(Zlib::Decompress(dst) == prefix);
}

TEST_CASE("Zlib.InvalidInput")
{
	Blob dst(32);
	CHECK_FALSE(Zlib::Compress(nullptr, 1, dst));
	CHECK(dst.isEmpty());
	CHECK_FALSE(Zlib::Decompress(nullptr, 1, dst));
	CHECK_FALSE(Zlib::Decompress(Blob{}, dst));

	for (const int32 level : { -1, 0, 10 })
	{
		CAPTURE(level);
		dst.resize(24);
		CHECK_FALSE(Zlib::Compress("abc", 3, dst, level));
		CHECK(dst.isEmpty());
	}

	dst.resize(128);
	CHECK_FALSE(Zlib::Compress((dst.data() + 1), 32, dst));
	CHECK(dst.isEmpty());
	dst = Zlib::Compress("abc", 3);
	CHECK_FALSE(Zlib::Decompress(dst, dst));
	CHECK(dst.isEmpty());
}

TEST_CASE("Zlib.SingleStream")
{
	const Blob frame = Zlib::Compress("Siv3D", 5);
	REQUIRE_FALSE(frame.isEmpty());
	Blob dst(32);
	for (size_t n = 0; n < frame.size(); ++n)
	{
		CHECK_FALSE(Zlib::Decompress(frame.data(), n, dst));
		CHECK(dst.isEmpty());
	}

	Blob invalid = frame;
	invalid[invalid.size() - 1] ^= Byte{ 1 };
	CHECK_FALSE(Zlib::Decompress(invalid, dst));
	CHECK(dst.isEmpty());
	invalid = frame;
	invalid.push_back(Byte{ 0 });
	CHECK_FALSE(Zlib::Decompress(invalid, dst));
	invalid = frame;
	invalid.append(frame);
	CHECK_FALSE(Zlib::Decompress(invalid, dst));

	// Raw Deflate and a zlib stream requiring a preset dictionary.
	CHECK_FALSE(Zlib::Decompress((frame.data() + 2), (frame.size() - 6), dst));
	constexpr uint8 withDictionary[] = {
		0x78, 0xBB, 0x05, 0x54, 0x01, 0xAA, 0x0B, 0x06, 0x11, 0x00, 0x05, 0x54, 0x01, 0xAA
	};
	CHECK_FALSE(Zlib::Decompress(withDictionary, sizeof(withDictionary), dst));
	CHECK(dst.isEmpty());
}

TEST_CASE("Zlib.FileToFile")
{
	const FilePath input = Test::OutputPath(U"zlib/入力.bin");
	const FilePath compressed = Test::OutputPath(U"zlib/圧縮/sub/frame.z");
	const FilePath output = Test::OutputPath(U"zlib/展開/sub/展開.bin");
	const FilePath limited = Test::OutputPath(U"zlib/limited/");
	const Blob original = MakeZlibInput(128 * 1024);
	REQUIRE(original.save(input));
	CHECK_FALSE(Zlib::CompressFileToFile(input, compressed, 0));
	CHECK_FALSE(FileSystem::Exists(Test::OutputPath(U"zlib/圧縮")));
	REQUIRE(Zlib::CompressFileToFile(input, compressed));
	CHECK(Zlib::Decompress(Blob{ compressed }) == original);

	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, (limited + U"output.bin"), { .maxOutputBytes = (original.size() - 1) }));
	CHECK(FileSystem::IsEmptyDirectory(limited));
	REQUIRE(Zlib::DecompressFileToFile(compressed, output, { .maxOutputBytes = original.size() }));
	CHECK(Blob{ output } == original);
	CHECK_FALSE(Zlib::CompressFileToFile(input, input));
	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, input));
	CHECK(Blob{ input } == original);

	const Blob previous{ "keep", 4 };
	REQUIRE(previous.save(output));
	CHECK_FALSE(Zlib::CompressFileToFile(input, output));
	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, output));
	CHECK(Blob{ output } == previous);
}

TEST_CASE("Zlib.FileBoundaries")
{
	const FilePath root = Test::OutputPath(U"zlib/boundary/");
	const FilePath source = (root + U"input.bin");
	const FilePath compressed = (root + U"output.z");
	const FilePath output = (root + U"result.bin");
	REQUIRE(Blob{}.save(source));
	REQUIRE(Zlib::CompressFileToFile(source, compressed));
	CHECK_FALSE(Zlib::CompressFileToFile(source, (source + U"/sub/output.z")));
	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, (source + U"/sub/output.bin")));
	CHECK(FileSystem::IsFile(source));
	REQUIRE(Zlib::DecompressFileToFile(compressed, output, { .maxOutputBytes = 0 }));
	REQUIRE(FileSystem::IsFile(output));
	CHECK(FileSystem::FileSize(output) == 0);

	const FilePath rejected = (root + U"rejected.bin");
	Blob frame = Zlib::Compress(MakeZlibInput(96 * 1024));
	REQUIRE_FALSE(frame.isEmpty());
	frame.push_back(Byte{ 0 });
	REQUIRE(frame.save(compressed));
	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, rejected));
	CHECK_FALSE(FileSystem::Exists(rejected));
	frame.resize(frame.size() - 2);
	REQUIRE(frame.save(compressed));
	CHECK_FALSE(Zlib::DecompressFileToFile(compressed, rejected));
	CHECK_FALSE(FileSystem::Exists(rejected));
	CHECK(FileSystem::DirectoryContents(root).size() == 3);
}
