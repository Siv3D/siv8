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
# include <random>

static_assert(std::movable<ZIPWriter> && (not std::copyable<ZIPWriter>));
static_assert(std::movable<ZIPReader> && (not std::copyable<ZIPReader>));

TEST_CASE("ZIPWriter.RoundTrip")
{
	for (const bool encrypted : { false, true })
	{
		CAPTURE(encrypted);
		const Optional<String> password = (encrypted ? Optional<String>{ U"星🌟" } : none);
		MemoryWriter memory;
		ZIPWriter writer{ memory, { .password = password } };
		REQUIRE(writer);
		Blob data(3 * 65536 + 1);
		for (size_t i = 0; i < data.size(); ++i)
		{
			data[i] = static_cast<Byte>(i % 251);
		}
		REQUIRE(writer.add(U"画像/星.png", data, ZIPCompression::Store));
		ZIPWriter moved{ std::move(writer) };
		CHECK_FALSE(writer);
		REQUIRE(moved.add(U"星", data));
		REQUIRE(moved.add(U"empty", {}));
		REQUIRE(moved.add(U"zero", {}, ZIPCompression::Store));
		REQUIRE(moved.addDirectory(U"folder"));
		REQUIRE(moved.close());
		CHECK_FALSE(moved);

		Blob embedded{ "prefix", 6 };
		embedded.append(memory.getBlob());
		MemoryReader source{ std::move(embedded) };
		REQUIRE(source.setPos(6) == 6);
		ZIPReader reader{ std::move(source) };
		REQUIRE(reader);
		ZIPReader zip = std::move(reader);
		CHECK_FALSE(reader);
		REQUIRE(zip.entries().size() == 5);
		CHECK(zip.entries()[0].name == U"画像/星.png");
		CHECK(zip.entries()[0].compression == ZIPCompression::Store);
		CHECK(zip.entries()[0].encryption == (encrypted ? ZIPEncryption::AES256 : ZIPEncryption::Unencrypted));
		CHECK(zip.entries()[1].uncompressedSize == data.size());
		CHECK(zip.entries()[1].compressedSize < data.size());
		CHECK(zip.entries()[4].type == ZIPEntryType::Directory);
		CHECK(zip.entries()[4].name == U"folder/");
		CHECK_FALSE(zip.extract(4));
		Blob scratch(12);
		const ZIPExtractOptions options{ .password = password, .maxOutputBytes = data.size() };
		for (const size_t i : { 1, 0, 1 })
		{
			REQUIRE(zip.extractToBlob(i, scratch, options));
			CHECK(scratch == data);
		}
		const auto limit = zip.extractToBlob(U"星", scratch, { .password = password, .maxOutputBytes = data.size() - 1 });
		REQUIRE_FALSE(limit);
		CHECK(limit.error().code == ZIPErrorCode::LimitExceeded);
		CHECK(scratch.isEmpty());
		for (const auto name : { U"empty", U"zero" })
		{
			const auto empty = zip.extract(name, { .password = password, .maxOutputBytes = 0 });
			REQUIRE(empty);
			CHECK_FALSE(empty->isOpen());
			if (encrypted)
			{
				CHECK_FALSE(zip.extract(name, { .password = U"wrong" }));
				CHECK_FALSE(zip.extract(name, { .password = U"" }));
			}
		}
		auto file = zip.extract(U"星", options);
		REQUIRE(file);
		zip.close();
		scratch.resize(data.size());
		CHECK(file->readFully(scratch.data(), data.size()));
		CHECK(scratch == data);
	}
}

TEST_CASE("ZIPWriter.DeflateFinishBoundary")
{
	// Two stored Deflate blocks add 10 bytes. Exercise the last byte of
	// minizip-ng's buffer, where zlib 1.4 can return Z_STREAM_END with no space left.
	constexpr size_t BufferSize = 32767;
	for (const size_t rawSize : { (BufferSize - 1), BufferSize, (BufferSize + 1) })
	{
		Blob data(rawSize - 10);
		std::mt19937 rng{ 12345 };
		for (auto& byte : data)
		{
			byte = static_cast<Byte>(rng() & 0xFF);
		}

		for (const bool encrypted : { false, true })
		{
			CAPTURE(rawSize, encrypted);
			const Optional<String> password = (encrypted ? Optional<String>{ U"sample" } : none);
			MemoryWriter memory;
			ZIPWriter writer{ memory, { .password = password } };
			REQUIRE(writer.add(U"x", data, ZIPCompression::Deflate));
			REQUIRE(writer.close());

			ZIPReader reader{ MemoryReader{ memory.extractBlob() } };
			REQUIRE(reader);
			REQUIRE(reader.entries().size() == 1);
			const auto& entry = reader.entries()[0];
			CHECK(entry.compression == ZIPCompression::Deflate);
			CHECK(entry.compressedSize == (rawSize + (encrypted ? 28 : 0))); // AES-256 salt, verifier and tag
			const auto result = reader.extractToBlob(0, { .password = password });
			REQUIRE(result);
			CHECK(*result == data);
		}
	}
}

TEST_CASE("ZIPWriter.AuthenticationAndCRC")
{
	for (const auto method : { ZIPCompression::Store, ZIPCompression::Deflate })
	{
		for (const size_t size : { 0, 65536 })
		{
			CAPTURE(method, size);
			MemoryWriter memory;
			ZIPWriter writer{ memory, { .password = U"sample" } };
			const Blob data(size);
			REQUIRE(writer.add(U"x", data, method));
			REQUIRE(writer.close());
			Blob archive = memory.extractBlob();
			// One entry, no descriptor or archive comment. Locate its authentication code before the directory.
			const auto end = archive.subspan(archive.size() - 22);
			const size_t cd = (AsUint8(end[16]) | (AsUint8(end[17]) << 8) | (AsUint8(end[18]) << 16));
			REQUIRE(cd < archive.size() - 46);
			REQUIRE(cd > 30);
			for (const size_t offset : { cd - 1, cd + 16 }) // AES tag only, then the AE-1 CRC only
			{
				archive[offset] ^= Byte{ 1 };
				ZIPReader zip{ MemoryReader{ archive } };
				REQUIRE(zip);
				Blob dst(4);
				const auto result = zip.extractToBlob(0, dst, { .password = U"sample" });
				REQUIRE_FALSE(result);
				CHECK(result.error().code == ZIPErrorCode::InvalidPasswordOrCorruptData);
				CHECK(dst.isEmpty());
				archive[offset] ^= Byte{ 1 };
			}
		}
	}
}

TEST_CASE("ZIPWriter.EmptyAndLimits")
{
	MemoryWriter memory;
	ZIPWriter writer{ memory };
	REQUIRE(writer.close());
	ZIPReader reader{ MemoryReader{ memory.extractBlob() }, { .maxEntries = 0, .maxCentralDirectoryBytes = 0 } };
	REQUIRE(reader);
	CHECK(reader.entries().isEmpty());
	CHECK_FALSE(reader.extract(0));
	REQUIRE(writer.open(memory));
	REQUIRE(writer.add(U"x", {}, ZIPCompression::Store));
	REQUIRE(writer.close());
	const Blob& input = memory.getBlob();
	CHECK_FALSE(reader.open(MemoryReader{ input }, { .maxEntries = 0 }));
	CHECK(reader.error().code == ZIPErrorCode::LimitExceeded);
	CHECK_FALSE(reader.open(MemoryReader{ input }, { .maxCentralDirectoryBytes = 46 }));
	CHECK(reader.error().code == ZIPErrorCode::LimitExceeded);
	REQUIRE(reader.open(std::make_unique<MemoryReader>(input), { .maxEntries = 1, .maxCentralDirectoryBytes = 47 }));
	CHECK(reader.extract(0));
	CHECK_FALSE(reader.open(MemoryViewReader{ input.data(), input.size() - 1 }));
	CHECK_FALSE(reader);
	CHECK(reader.entries().isEmpty());
	CHECK_FALSE(writer.open(memory));
	CHECK_FALSE(memory.getBlob().isEmpty());
}

TEST_CASE("ZIPWriter.CancelAndInvalidInput")
{
	MemoryWriter memory;
	const String badCharacter(1, static_cast<char32>(0xD800));
	for (const String& password : { String{}, String{ U"a\0b", 3 }, badCharacter, String(43, U'鍵') })
	{
		ZIPWriter writer{ memory, { .password = password } };
		CHECK_FALSE(writer);
		CHECK(writer.error().code == ZIPErrorCode::InvalidPassword);
	}
	const String password(128, U'a');
	ZIPWriter writer{ memory, { .password = password } };
	REQUIRE(writer.add(U"x", {}));
	REQUIRE(writer.close());
	ZIPReader zip{ MemoryReader{ memory.extractBlob() } };
	CHECK(zip.extract(0, { .password = password }));
	CHECK_FALSE(zip.extract(0, { .password = (password + U'a') }));
	for (const auto name : { U"", U"x/", U"/abs", U"../x", U"c:/x", U"a\\b", U"CON", U"x/Lpt².txt", U"a//b", U"x/..", U"Nul .txt", U"X " })
	{
		REQUIRE(writer.open(memory));
		REQUIRE(writer.add(U"first", {}));
		const auto result = writer.add(name, {});
		REQUIRE_FALSE(result);
		CHECK(result.error().code == ZIPErrorCode::InvalidName);
		CHECK_FALSE(writer.close());
		CHECK(memory.getBlob().isEmpty());
	}
	for (const auto& [a, b] : { std::pair{ U"a", U"a" }, std::pair{ U"a/b", U"a" }, std::pair{ U"a", U"a/b" } })
	{
		REQUIRE(writer.open(memory));
		REQUIRE(writer.add(a, {}));
		CHECK_FALSE(writer.add(b, {}));
		CHECK(memory.getBlob().isEmpty());
	}
	REQUIRE(writer.open(memory));
	REQUIRE(writer.addDirectory(U"a"));
	CHECK_FALSE(writer.add(U"a", {}));
	REQUIRE(writer.open(memory));
	REQUIRE(writer.add(U"file", {}));
	writer.cancel();
	CHECK(memory.getBlob().isEmpty());
	{
		ZIPWriter unfinished{ memory };
		REQUIRE(unfinished.add(U"file", {}));
	}
	CHECK(memory.getBlob().isEmpty());
}

TEST_CASE("ZIPWriter.ShortWrite")
{
	class ShortWriter final : public MemoryWriter
	{
	public:

		using MemoryWriter::write;
		bool shortWrite = false;

		int64 write(const void* src, const int64 size) override
		{
			return MemoryWriter::write(src, (shortWrite ? (size - 1) : size));
		}
	};

	for (const bool encrypted : { false, true })
	{
		const ZIPWriterOptions options{ .password = (encrypted ? Optional<String>{ U"test" } : none) };
		ShortWriter memory;
		ZIPWriter writer{ memory, options };
		REQUIRE(writer.add(U"ok", {}));
		memory.shortWrite = true;
		const auto add = writer.add(U"failed", {});
		REQUIRE_FALSE(add);
		CHECK(add.error().code == ZIPErrorCode::IOError);
		CHECK_FALSE(writer.close());
		CHECK(memory.getBlob().isEmpty());

		memory.shortWrite = false;
		REQUIRE(writer.open(memory, options));
		REQUIRE(writer.add(U"ok", {}));
		memory.shortWrite = true;
		const auto close = writer.close();
		REQUIRE_FALSE(close);
		CHECK(close.error().code == ZIPErrorCode::IOError);
		CHECK(memory.getBlob().isEmpty());
	}
}
