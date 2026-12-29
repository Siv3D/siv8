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
	template <class T>
	void CheckZIPError(const Result<T, ZIPError>& result, const ZIPErrorCode code, const Optional<size_t> index = none)
	{
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
		if (index)
		{
			CHECK(result.error().entryIndex == index);
		}
	}
}

TEST_CASE("ZIPReader.ZipCryptoAndPlain")
{
	// Info-ZIP: zip -X -0 -P sample mix.zip sealed && zip -X -0 mix.zip plain
	Blob bytes = Base64Value{
		"UEsDBAoACQAAAAAAIVhpk3zCEQAAAAUAAAAGAAAAc2VhbGVk/BhHEbggYqacdetMIDOvpD1QSwcIaZN8whEAAAAF"
		"AAAAUEsDBAoAAAAAAAAAIVikg3CkBAAAAAQAAAAFAAAAcGxhaW5vcGVuUEsBAh4DCgAJAAAAAAAhWGmTfMIRAAAA"
		"BQAAAAYAAAAAAAAAAAAAAKSBAAAAAHNlYWxlZFBLAQIeAwoAAAAAAAAAIVikg3CkBAAAAAQAAAAFAAAAAAAAAAAA"
		"AACkgUUAAABwbGFpblBLBQYAAAAAAgACAGcAAABsAAAAAAA="
	}.decodeToBlob();

	ZIPReader zip{ MemoryViewReader{ std::span{ bytes } } };
	REQUIRE(zip);
	REQUIRE(zip.entries().size() == 2);
	CHECK(zip.entries()[0].encryption == ZIPEncryption::ZipCrypto);
	CHECK(zip.entries()[0].compression == ZIPCompression::Store);
	CHECK(zip.entries()[1].encryption == ZIPEncryption::Unencrypted);

	Blob dst(64);
	CheckZIPError(zip.extractToBlob(U"sealed", dst), ZIPErrorCode::PasswordRequired, 0);
	CHECK(dst.isEmpty());
	CheckZIPError(zip.extract(U"sealed", { .password = U"wrong" }), ZIPErrorCode::InvalidPasswordOrCorruptData, 0);
	const ZIPExtractOptions options{ .password = U"sample" };
	REQUIRE(zip.extractToBlob(U"sealed", dst, options));
	CHECK(dst == Blob{ "stage", 5 });
	REQUIRE(zip.extractToBlob(U"plain", dst, options));
	CHECK(dst == Blob{ "open", 4 });
	REQUIRE(zip.extractToBlob(0, dst, options));
	CHECK(dst == Blob{ "stage", 5 });

	zip.close();
	// Damage the final encrypted byte while preserving the password verifier.
	bytes[52] ^= Byte{ 1 };
	REQUIRE(zip.open(MemoryReader{ std::move(bytes) }));
	CheckZIPError(zip.extractToBlob(0, dst, options), ZIPErrorCode::InvalidPasswordOrCorruptData, 0);
	CHECK(dst.isEmpty());
}

TEST_CASE("ZIPReader.WinZipAES.Deflate")
{
	// bsdtar --format zip --options zip:encryption=aes{128,256} --passphrase sample -cf archive.zip sealed
	// AE-2 omits the CRC. No plaintext may escape when only the authentication code is damaged.
	const auto check = [](Blob bytes, const ZIPEncryption encryption, const size_t lastTagByte)
	{
		ZIPReader zip{ MemoryReader{ bytes } };
		REQUIRE(zip);
		REQUIRE(zip.entries().size() == 1);
		CHECK(zip.entries()[0].encryption == encryption);
		CHECK(zip.entries()[0].compression == ZIPCompression::Deflate);
		CHECK(zip.entries()[0].uncompressedSize == 5);

		const ZIPExtractOptions options{ .password = U"sample" };
		Blob dst;
		REQUIRE(zip.extractToBlob(U"sealed", dst, options));
		CHECK(dst == Blob{ "stage", 5 });
		bytes[lastTagByte] ^= Byte{ 1 };
		REQUIRE(zip.open(MemoryReader{ std::move(bytes) }));
		CheckZIPError(zip.extractToBlob(U"sealed", dst, options), ZIPErrorCode::InvalidPasswordOrCorruptData, 0);
		CHECK(dst.isEmpty());
	};

	check(Base64Value{
		"UEsDBBQACQBjAAAAIVgAAAAAAAAAAAAAAAAGACsAc2VhbGVkdXgLAAEE9QEAAAQAAAAAAZkHAAIAQUUBCABVVA0A"
		"B/CBkWXwgZFlxsEia+xyaiRwo8zVks/BR2OibCH1AZx03jXN1xu2FVBLBwgAAAAAGwAAAAUAAABQSwECFAMUAAkA"
		"YwAAACFYAAAAABsAAAAFAAAABgAjAAAAAAAAAAAApIEAAAAAc2VhbGVkdXgLAAEE9QEAAAQAAAAAAZkHAAIAQUUB"
		"CABVVAUAAfCBkWVQSwUGAAAAAAEAAQBXAAAAegAAAAAA"
	}.decodeToBlob(), ZIPEncryption::AES128, 105);

	check(Base64Value{
		"UEsDBBQACQBjAAAAIVgAAAAAAAAAAAAAAAAGACsAc2VhbGVkdXgLAAEE9QEAAAQAAAAAAZkHAAIAQUUDCABVVA0A"
		"B/CBkWXwgZFlxsEia8/IkW8098ZTNR2iS8isT5gn6dgIPLgC8mN8Obq/SV7Ieuk1UEsHCAAAAAAjAAAABQAAAFBL"
		"AQIUAxQACQBjAAAAIVgAAAAAIwAAAAUAAAAGACMAAAAAAAAAAACkgQAAAABzZWFsZWR1eAsAAQT1AQAABAAAAAAB"
		"mQcAAgBBRQMIAFVUBQAB8IGRZVBLBQYAAAAAAQABAFcAAACCAAAAAAA="
	}.decodeToBlob(), ZIPEncryption::AES256, 113);
}

TEST_CASE("ZIPReader.WinZipAES.Store")
{
	// pyzipper 0.3.6, AE-1 at 128/192/256 bits followed by AE-2 at 192 bits.
	const Blob bytes = Base64Value{
		"UEsDBBQAAQBjAKEOkV1pk3zCGQAAAAUAAAABAAsAYQGZBwABAEFFAQAA4Wv5Tagb53FlDxlg6BekL9L+hgSOyMNC"
		"eFBLAwQUAAEAYwChDpFdaZN8wh0AAAAFAAAAAQALAGIBmQcAAQBBRQIAAH63ZCqeuOGEIvuyhb+NHZ29/V6KJuwS"
		"fFQAbwP0UEsDBBQAAQBjAKEOkV1pk3zCIQAAAAUAAAABAAsAYwGZBwABAEFFAwAAAjoe12symuV3m8FNsV7w669C"
		"mOpNLact1Ho/dddYl81yUEsDBBQAAQBjAKEOkV0AAAAAHQAAAAUAAAABAAsAZAGZBwACAEFFAgAASY0O1vQOtmaG"
		"cQXKXg2Mos0eUvmBvMV3UjzcmrZQSwECFAMUAAEAYwChDpFdaZN8whkAAAAFAAAAAQALAAAAAAAAAAAAgAEAAAAA"
		"YQGZBwABAEFFAQAAUEsBAhQDFAABAGMAoQ6RXWmTfMIdAAAABQAAAAEACwAAAAAAAAAAAIABQwAAAGIBmQcAAQBB"
		"RQIAAFBLAQIUAxQAAQBjAKEOkV1pk3zCIQAAAAUAAAABAAsAAAAAAAAAAACAAYoAAABjAZkHAAEAQUUDAABQSwEC"
		"FAMUAAEAYwChDpFdAAAAAB0AAAAFAAAAAQALAAAAAAAAAAAAgAHVAAAAZAGZBwACAEFFAgAAUEsFBgAAAAAEAAQA"
		"6AAAABwBAAAAAA=="
	}.decodeToBlob();
	ZIPReader zip{ std::make_unique<MemoryViewReader>(std::span{ bytes }) };
	REQUIRE(zip);

	constexpr ZIPEncryption expected[] = {
		ZIPEncryption::AES128, ZIPEncryption::AES192, ZIPEncryption::AES256, ZIPEncryption::AES192
	};
	REQUIRE(zip.entries().size() == std::size(expected));
	for (size_t i = 0; i < std::size(expected); ++i)
	{
		CAPTURE(i);
		CHECK(zip.entries()[i].encryption == expected[i]);
		CHECK(zip.entries()[i].compression == ZIPCompression::Store);
		const auto result = zip.extractToBlob(i, { .password = U"パス" });
		REQUIRE(result);
		CHECK(*result == Blob{ "stage", 5 });
	}
}

TEST_CASE("ZIPReader.LegacyName")
{
	// ZIP without the UTF-8 flag. The second byte in the CP932 encoding of 表 is 0x5C.
	const Blob bytes = Base64Value{
		"UEsDBBQAAAAAAAAAIQCzsIlkBQAAAAUAAAAGAAAAlVwudHh0Y3A5MzJQSwECFAMUAAAAAAAAACEAs7CJZAUAAAAF"
		"AAAABgAAAAAAAAAAAAAAgAEAAAAAlVwudHh0UEsFBgAAAAABAAEANAAAACkAAAAAAA=="
	}.decodeToBlob();
	ZIPReader zip{ MemoryReader{ bytes } };
	CHECK_FALSE(zip);
	CHECK(zip.error().code == ZIPErrorCode::InvalidName);
	REQUIRE(zip.open(MemoryReader{ bytes }, { .useCP932 = true }));
	const auto file = zip.extractToBlob(U"表.txt");
	REQUIRE(file);
	CHECK(*file == Blob{ "cp932", 5 });
}

TEST_CASE("ZIPReader.UnicodePath")
{
	// Python zipfile, Unicode Path field with a valid CRC, an invalid CRC and a UTF-8 flagged name.
	ZIPReader zip{ MemoryReader{ Base64Value{
		"UEsDBBQAAAAAAAAAIQC379yDAQAAAAEAAAADAAwAYWJjdXAIAAHCQSQ15pifMVBLAwQUAAAAAAAAACEADb7VGgEA"
		"AAABAAAAAwAMAGRlZnVwCAABAAAAAOaYnzJQSwMEFAAACAAAoQ6RXZuO0m0BAAAAAQAAAAMAAADnqbozUEsBAhQD"
		"FAAAAAAAAAAhALfv3IMBAAAAAQAAAAMADAAAAAAAAAAAAIABAAAAAGFiY3VwCAABwkEkNeaYn1BLAQIUAxQAAAAA"
		"AAAAIQANvtUaAQAAAAEAAAADAAwAAAAAAAAAAACAAS4AAABkZWZ1cAgAAQAAAADmmJ9QSwECFAMUAAAIAAChDpFd"
		"m47SbQEAAAABAAAAAwAAAAAAAAAAAAAAgAFcAAAA56m6UEsFBgAAAAADAAMAqwAAAH4AAAAAAA=="
	}.decodeToBlob() }, { .useCP932 = true } };
	REQUIRE(zip);
	REQUIRE(zip.entries().size() == 3);
	CHECK(zip.entries()[0].name == U"星");
	CHECK(zip.entries()[1].name == U"def");
	CHECK(zip.entries()[2].name == U"空");
	CHECK(zip.extract(U"星"));
	CheckZIPError(zip.extract(U"abc"), ZIPErrorCode::EntryNotFound);
}

TEST_CASE("ZIPReader.DuplicateAndUnsupported")
{
	// Python zipfile: two stored entries named x followed by BZip2-compressed X.
	ZIPReader zip{ MemoryReader{ Base64Value{
		"UEsDBBQAAAAAAKEOkV2379yDAQAAAAEAAAABAAAAeDFQSwMEFAAAAAAAoQ6RXQ2+1RoBAAAAAQAAAAEAAAB4MlBL"
		"AwQuAAAADAChDpFdm47SbSUAAAABAAAAAQAAAFhCWmg5MUFZJlNZaIYLAgAAAAgACAAgACEYRoLuSKcKEg0QwWBA"
		"UEsBAhQDFAAAAAAAoQ6RXbfv3IMBAAAAAQAAAAEAAAAAAAAAAAAAAIABAAAAAHhQSwECFAMUAAAAAAChDpFdDb7V"
		"GgEAAAABAAAAAQAAAAAAAAAAAAAAgAEgAAAAeFBLAQIuAy4AAAAMAKEOkV2bjtJtJQAAAAEAAAABAAAAAAAAAAAA"
		"AACAAUAAAABYUEsFBgAAAAADAAMAjQAAAIQAAAAAAA=="
	}.decodeToBlob() } };
	REQUIRE(zip);
	REQUIRE(zip.entries().size() == 3);
	CHECK(zip.entries()[2].compression == ZIPCompression::Unsupported);
	CheckZIPError(zip.extract(U"x"), ZIPErrorCode::DuplicateEntry);
	CheckZIPError(zip.extract(U"X"), ZIPErrorCode::Unsupported, 2);
	CheckZIPError(zip.extract(U"*"), ZIPErrorCode::EntryNotFound);
	CheckZIPError(zip.extract(3), ZIPErrorCode::EntryNotFound);

	Blob dst;
	REQUIRE(zip.extractToBlob(1, dst));
	CHECK(dst == Blob{ "2", 1 });
	REQUIRE(zip.extractToBlob(0, dst));
	CHECK(dst == Blob{ "1", 1 });
}

TEST_CASE("ZIPReader.ShortReadsAndIOErrors")
{
	class ChunkReader final : public MemoryReader
	{
	public:

		using MemoryReader::MemoryReader;
		using MemoryReader::read;
		bool fail = false;

		int64 read(void* dst, const int64 size) override
		{
			return (fail ? 0 : MemoryReader::read(dst, std::min<int64>(size, 3)));
		}
	};

	MemoryWriter memory;
	ZIPWriter writer{ memory };
	const Blob payload{ "short reads", 11 };
	REQUIRE(writer.add(U"x", payload));
	REQUIRE(writer.close());
	auto input = std::make_unique<ChunkReader>(memory.extractBlob());
	auto* const view = input.get();
	ZIPReader reader{ std::move(input) };
	REQUIRE(reader);
	Blob dst;
	REQUIRE(reader.extractToBlob(0, dst));
	CHECK(dst == payload);
	view->fail = true;
	CheckZIPError(reader.extractToBlob(0, dst), ZIPErrorCode::IOError, 0);
	CHECK(dst.isEmpty());
	view->fail = false;
	REQUIRE(reader.extractToBlob(0, dst));
	CHECK(dst == payload);
}

TEST_CASE("ZIPReader.CentralDirectorySignature")
{
	MemoryWriter memory;
	ZIPWriter writer{ memory };
	const Blob payload{ "stage", 5 };
	REQUIRE(writer.add(U"x", payload));
	REQUIRE(writer.close());
	const Blob archive = memory.extractBlob();

	// One 47-byte directory entry and a 22-byte end record with no archive comment.
	REQUIRE(archive.size() >= (47 + 22));
	REQUIRE(archive[archive.size() - 22 + 12] == Byte{ 47 });
	const auto withTail = [&archive](const Blob& tail)
	{
		Blob data = archive;
		data.insert((data.end() - 22), tail.begin(), tail.end());
		data[data.size() - 22 + 12] = static_cast<Byte>(47 + tail.size());
		return MemoryReader{ std::move(data) };
	};

	// APPNOTE 4.3.13 record with four opaque bytes. No signature verification.
	const Blob record{ "PK\x05\x05\x04\0test", 10 };
	ZIPReader reader;
	REQUIRE(reader.open(withTail(record), { .maxCentralDirectoryBytes = 57 }));
	REQUIRE(reader.entries().size() == 1);
	const auto file = reader.extractToBlob(U"x");
	REQUIRE(file);
	CHECK(*file == payload);
	CheckZIPError(reader.open(withTail(record), { .maxCentralDirectoryBytes = 56 }), ZIPErrorCode::LimitExceeded);

	CheckZIPError(reader.open(withTail(record.take(5))), ZIPErrorCode::CorruptData);
	CheckZIPError(reader.open(withTail(record.take(9))), ZIPErrorCode::CorruptData);
	Blob invalid = record;
	invalid[0] ^= Byte{ 1 };
	CheckZIPError(reader.open(withTail(invalid)), ZIPErrorCode::CorruptData);
	Blob duplicate = record;
	duplicate.append(record);
	CheckZIPError(reader.open(withTail(duplicate)), ZIPErrorCode::CorruptData);
	CHECK(reader.entries().isEmpty());
}

TEST_CASE("ZIPReader.DeclaredSize")
{
	MemoryWriter memory;
	ZIPWriter writer{ memory };
	REQUIRE(writer.add(U"x", Blob{ "abcd", 4 }));
	REQUIRE(writer.close());
	Blob data = memory.extractBlob();
	// One fixed-size central header, a one-byte name and an end record.
	REQUIRE(data.size() > 69);
	const size_t cd = (data.size() - 69);
	REQUIRE(data[cd + 24] == Byte{ 4 });
	for (const Byte size : { Byte{ 0 }, Byte{ 3 }, Byte{ 5 } })
	{
		data[cd + 24] = size;
		ZIPReader reader{ MemoryReader{ data } };
		REQUIRE(reader);
		Blob dst(16);
		CheckZIPError(reader.extractToBlob(0, dst), ZIPErrorCode::CorruptData, 0);
		CHECK(dst.isEmpty());
	}
}
