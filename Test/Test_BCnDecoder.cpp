//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "CodecIOTest.hpp"
# include <limits>
# include <numeric>

namespace
{
	constexpr size_t DDSHeaderBytes = (4 + 124);

	void SetDDSField(Blob& dds, const size_t offset, const uint32 value)
	{
		// DDS fields are little-endian DWORDs, including the DX10 extension.
		for (size_t i = 0; i < 4; ++i)
		{
			dds.data()[offset + i] = static_cast<Byte>((value >> (8 * i)) & 0xFF);
		}
	}

	Optional<ImageInfo> GetInfo(const Blob& dds)
	{
		return BCnDecoder{}.getImageInfo(MemoryViewReader{ dds.data(), dds.size() });
	}

	Image DecodeImage(const Blob& dds)
	{
		return BCnDecoder{}.decode(std::make_unique<MemoryViewReader>(dds.data(), dds.size()), {}, PremultiplyAlpha::No);
	}

	BCnData DecodeNative(const Blob& dds, const bool sRGB = false)
	{
		return BCnDecoder{}.decodeNative(std::make_unique<MemoryViewReader>(dds.data(), dds.size()), sRGB);
	}

	void CheckInvalidHeader(const Blob& dds)
	{
		CHECK_FALSE(GetInfo(dds));
		CHECK_FALSE(DecodeImage(dds));
		CHECK_FALSE(DecodeNative(dds));
	}
}

TEST_CASE("BCnDecoder.embedded")
{
	const Image image{ 8, 4, Palette::White };
	const BCnEncoder encoder;
	for (const auto& dds : { encoder.encodeBC1(image), encoder.encodeBC7(image) })
	{
		Blob pack{ "PACK", 4 };
		pack.append(dds);
		auto reader = std::make_unique<Test::ChunkedReader>(pack, pack.ssize());
		REQUIRE(reader->setPos(4) == 4);
		const auto info = BCnDecoder{}.getImageInfo(*reader);
		REQUIRE(info);
		CHECK(info->size == image.size());
		CHECK(info->imageFormat == ImageFormat::BCn);
		CHECK(reader->getPos() == 4);
		CHECK(BCnDecoder{}.decodeNative(std::move(reader), false).size == image.size());
	}
}

TEST_CASE("BCnDecoder.legacy_mip_caps")
{
	const Image image{ 12, 8, Palette::White };
	const BCnEncoder encoder;
	for (auto dds : { encoder.encodeBC3(image), encoder.encodeBC7(image) })
	{
		const BCnData expected = DecodeNative(dds);
		REQUIRE(expected.textures.size() == 4);
		SetDDSField(dds, 24, 1); // Older 2D files wrote 1 in the depth field without DDSD_DEPTH.
		SetDDSField(dds, 108, 0x1000); // DDSCAPS_TEXTURE only.
		REQUIRE(GetInfo(dds));
		CHECK(DecodeImage(dds).size() == image.size());
		CHECK(DecodeNative(dds).textures == expected.textures);
	}
}

TEST_CASE("BCnDecoder.complete_base_required")
{
	const ScopedLogSilencer silence;
	const Image source{ 12, 8, Palette::White }; // Two rows of compressed blocks.
	const BCnEncoder encoder;
	const std::pair<TextureFormat, Blob> files[] = {
		{ TextureFormat::BC1_RGBA_Unorm, encoder.encodeBC1(source, GenerateMipmaps::No) },
		{ TextureFormat::BC3_RGBA_Unorm, encoder.encodeBC3(source, GenerateMipmaps::No) },
		{ TextureFormat::BC4_R_Unorm, encoder.encodeBC4(source, GenerateMipmaps::No) },
		{ TextureFormat::BC5_RG_Unorm, encoder.encodeBC5(source, GenerateMipmaps::No) },
		{ TextureFormat::BC7_RGBA_Unorm, encoder.encodeBC7(source, GenerateMipmaps::No) },
	};

	for (const auto& [format, dds] : files)
	{
		CAPTURE(format.value());
		REQUIRE(dds);
		REQUIRE(GetInfo(dds));
		CHECK(DecodeImage(dds).size() == source.size());
		const BCnData native = DecodeNative(dds);
		REQUIRE(native);
		CHECK(native.format == format);
		REQUIRE(native.textures.size() == 1);
		CHECK(native.textures[0].size() == format.packedDataSize(source.size()));

		const Blob shortBase = dds.slice(0, dds.size() - 1);
		CHECK_FALSE(DecodeImage(shortBase));
		CHECK_FALSE(DecodeNative(shortBase));
	}
}

TEST_CASE("BCnDecoder.declared_mip_chain")
{
	const ScopedLogSilencer silence;
	const Image source{ 12, 8, Palette::Red };
	Blob dds = BCnEncoder{}.encodeBC1(source);
	// 12x8 -> 6x4 -> 3x2 -> 1x1. Each BC1 block occupies 8 bytes.
	constexpr std::array<size_t, 4> LevelBytes{ 48, 16, 8, 8 };
	REQUIRE(dds.size() == (DDSHeaderBytes + 48 + 16 + 8 + 8));
	const Image base = DecodeImage(dds);
	REQUIRE(base.size() == source.size());

	SECTION("Declared prefix through any level, including an implicit base")
	{
		for (uint32 count = 0; count <= LevelBytes.size(); ++count)
		{
			CAPTURE(count);
			const uint32 levels = Max(count, 1u);
			const size_t end = DDSHeaderBytes + std::accumulate(LevelBytes.begin(), LevelBytes.begin() + levels, size_t{ 0 });
			Blob prefix = dds.slice(0, end);
			SetDDSField(prefix, 28, count); // dwMipMapCount
			REQUIRE(GetInfo(prefix));
			CHECK(DecodeImage(prefix) == base);
			const BCnData native = DecodeNative(prefix);
			REQUIRE(native);
			CHECK(native.size == source.size());
			REQUIRE(native.textures.size() == levels);
			size_t offset = DDSHeaderBytes;
			for (uint32 level = 0; level < levels; ++level)
			{
				CHECK(native.textures[level] == dds.slice(offset, LevelBytes[level]));
				offset += LevelBytes[level];
			}
		}
	}

	SECTION("Missing byte in each declared lower mip")
	{
		size_t end = (DDSHeaderBytes + LevelBytes[0]);
		for (uint32 level = 1; level < LevelBytes.size(); ++level)
		{
			CAPTURE(level);
			end += LevelBytes[level];
			Blob truncated = dds.slice(0, end - 1);
			SetDDSField(truncated, 28, level + 1);
			CHECK(GetInfo(truncated));
			CHECK(DecodeImage(truncated) == base);
			CHECK_FALSE(DecodeNative(truncated));
		}
	}

	SECTION("Declared count beyond 1x1")
	{
		dds.resize(dds.size() + 8); // Enough bytes for one more block.
		for (const uint32 count : { 5u, std::numeric_limits<uint32>::max() })
		{
			CAPTURE(count);
			SetDDSField(dds, 28, count);
			CheckInvalidHeader(dds);
		}
	}

	SECTION("Wrong DDS signature")
	{
		dds.data()[0] = Byte{ 0 };
		CheckInvalidHeader(dds);
	}

	SECTION("Partial reads and early end despite an advertised complete file")
	{
		const size_t baseEnd = (DDSHeaderBytes + LevelBytes[0]);
		const BCnDecoder decoder;
		const BCnData complete = DecodeNative(dds);
		REQUIRE(complete);
		for (const size_t end : { baseEnd - 1, dds.size() - 1, dds.size() })
		{
			CAPTURE(end);
			const Image decoded = decoder.decode(std::make_unique<Test::ChunkedReader>(dds, static_cast<int64>(end)), {}, PremultiplyAlpha::No);
			if (end < baseEnd) { CHECK_FALSE(decoded); }
			else { CHECK(decoded == base); }
			const BCnData native = decoder.decodeNative(std::make_unique<Test::ChunkedReader>(dds, static_cast<int64>(end)), false);
			if (end < dds.size()) { CHECK_FALSE(native); }
			else { CHECK(native.textures == complete.textures); }
		}
	}
}

TEST_CASE("BCnDecoder.unsupported_headers")
{
	const ScopedLogSilencer silence;
	const Image white{ 4, 4, Palette::White };
	const Blob source = BCnEncoder{}.encodeBC7(white);
	REQUIRE(GetInfo(source));
	const std::pair<size_t, uint32> invalidFields[] = {
		{ 4, 120 }, // dwSize
		{ 8, 0x800000 }, // DDSD_DEPTH
		{ 12, 0 }, { 16, 16385 }, // height, width
		{ 76, 0 }, { 80, 0 }, { 84, 0 }, // pixel format size, flags, FourCC
		{ 112, 0x200 }, { 112, 0x200000 }, // cube, volume
		{ 128, 28 }, // DXGI_FORMAT_R8G8B8A8_UNORM
		{ 132, 4 }, // 3D resource
		{ 136, 4 }, // texture cube
		{ 140, 0 }, { 140, 2 }, // invalid or multiple array slices
	};
	for (const auto& [offset, value] : invalidFields)
	{
		CAPTURE(offset, value);
		Blob dds = source;
		SetDDSField(dds, offset, value);
		CheckInvalidHeader(dds);
	}
}

TEST_CASE("BCnDecoder.dx10_header")
{
	const ScopedLogSilencer silence;
	const Image white{ 4, 4, Palette::White };
	const Blob dds = BCnEncoder{}.encodeBC7(white, GenerateMipmaps::No);
	constexpr size_t DX10HeaderBytes = 20;
	REQUIRE(dds.size() == (DDSHeaderBytes + DX10HeaderBytes + 16));
	CHECK(DecodeNative(dds, true).format == TextureFormat::BC7_RGBA_Unorm_SRGB);
	const Blob header = dds.slice(0, DDSHeaderBytes + DX10HeaderBytes);
	CHECK(GetInfo(header));
	CHECK_FALSE(DecodeImage(header));
	CHECK_FALSE(DecodeNative(header));
	for (const size_t size : { DDSHeaderBytes - 1, DDSHeaderBytes + DX10HeaderBytes - 1 })
	{
		CAPTURE(size);
		CheckInvalidHeader(dds.slice(0, size));
		Test::ChunkedReader stopped{ dds, static_cast<int64>(size) };
		CHECK_FALSE(BCnDecoder{}.getImageInfo(stopped));
		CHECK(stopped.getPos() == 0);
	}
}
