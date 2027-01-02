//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "CodecIOTest.hpp"
# include <algorithm>
# include <array>
# include <chrono>
# include <cmath>
# include <cstring>
# include <iostream>
# include <limits>

namespace
{
	constexpr int64 DDSHeaderBytes = (4 + 124);
	constexpr int64 DX10HeaderBytes = 20;

	struct EncoderCase
	{
		TextureFormat format;
		int64 headerBytes;
		int64 blockBytes;
		bool (*save)(const BCnEncoder&, ImageView, FilePathView, GenerateMipmaps);
		bool (*write)(const BCnEncoder&, ImageView, IWriter&, GenerateMipmaps);
		Blob (*encode)(const BCnEncoder&, ImageView, GenerateMipmaps);
	};

	constexpr EncoderCase Encoders[]{
		{ TextureFormat::BC1_RGBA_Unorm, DDSHeaderBytes, 8,
			[](const BCnEncoder& e, ImageView image, FilePathView path, GenerateMipmaps mips) { return e.saveBC1(image, path, mips); },
			[](const BCnEncoder& e, ImageView image, IWriter& writer, GenerateMipmaps mips) { return e.encodeBC1(image, writer, mips); },
			[](const BCnEncoder& e, ImageView image, GenerateMipmaps mips) { return e.encodeBC1(image, mips); } },
		{ TextureFormat::BC3_RGBA_Unorm, DDSHeaderBytes, 16,
			[](const BCnEncoder& e, ImageView image, FilePathView path, GenerateMipmaps mips) { return e.saveBC3(image, path, mips); },
			[](const BCnEncoder& e, ImageView image, IWriter& writer, GenerateMipmaps mips) { return e.encodeBC3(image, writer, mips); },
			[](const BCnEncoder& e, ImageView image, GenerateMipmaps mips) { return e.encodeBC3(image, mips); } },
		{ TextureFormat::BC4_R_Unorm, DDSHeaderBytes, 8,
			[](const BCnEncoder& e, ImageView image, FilePathView path, GenerateMipmaps mips) { return e.saveBC4(image, path, mips); },
			[](const BCnEncoder& e, ImageView image, IWriter& writer, GenerateMipmaps mips) { return e.encodeBC4(image, writer, mips); },
			[](const BCnEncoder& e, ImageView image, GenerateMipmaps mips) { return e.encodeBC4(image, mips); } },
		{ TextureFormat::BC5_RG_Unorm, DDSHeaderBytes, 16,
			[](const BCnEncoder& e, ImageView image, FilePathView path, GenerateMipmaps mips) { return e.saveBC5(image, path, mips); },
			[](const BCnEncoder& e, ImageView image, IWriter& writer, GenerateMipmaps mips) { return e.encodeBC5(image, writer, mips); },
			[](const BCnEncoder& e, ImageView image, GenerateMipmaps mips) { return e.encodeBC5(image, mips); } },
		{ TextureFormat::BC7_RGBA_Unorm, (DDSHeaderBytes + DX10HeaderBytes), 16,
			[](const BCnEncoder& e, ImageView image, FilePathView path, GenerateMipmaps mips) { return e.saveBC7(image, path, mips); },
			[](const BCnEncoder& e, ImageView image, IWriter& writer, GenerateMipmaps mips) { return e.encodeBC7(image, writer, mips); },
			[](const BCnEncoder& e, ImageView image, GenerateMipmaps mips) { return e.encodeBC7(image, mips); } },
	};
}

TEST_CASE("BCnEncoder.registration_and_defaults")
{
	const ScopedLogSilencer silence;
	REQUIRE(ImageEncoder::IsRegistered(U"BCn"));
	CHECK_FALSE(ImageEncoder::Add<BCnEncoder>());
	const auto filter = FileDialogFilter::DDS();
	CHECK(filter.description == U"DDS");
	CHECK(filter.extensions == Array<String>{ U"dds" });
	CHECK(FileDialogFilter::AllImageFiles().extensions.contains(U"dds"));

	const BCnEncoder encoder;
	const Image image{ 12, 8, Arg::generator = [](const int32 x, const int32 y)
		{
			return Color{ (12 + 2 * x + 8 * y) };
		} };
	const Blob expected = encoder.encodeBC7(image, BC7Preset::PreferSpeed, GenerateMipmaps::Yes);
	REQUIRE(expected);
	CHECK(encoder.encode(image) == expected);
	CHECK(ImageEncoder::Encode(image, ImageFormat::BCn) == expected);
	MemoryWriter writer;
	REQUIRE(encoder.encode(image, writer));
	CHECK(writer.extractBlob() == expected);
	REQUIRE(ImageEncoder::Encode(image, ImageFormat::BCn, writer));
	CHECK(writer.getBlob() == expected);

	const auto path = Test::OutputPath(U"bcn/default.DDS");
	REQUIRE(image.save(path));
	CHECK(Blob{ path } == expected);
	const auto explicitPath = Test::OutputPath(U"bcn/explicit.bin");
	REQUIRE(image.save(explicitPath, ImageFormat::BCn));
	CHECK(Blob{ explicitPath } == expected);
	const auto direct = Test::OutputPath(U"bcn/direct.dds");
	REQUIRE(encoder.save(image, direct));
	CHECK(Blob{ direct } == expected);
	REQUIRE(encoder.saveBC3(image, direct));
	CHECK(Blob{ direct } == encoder.encodeBC3(image));
	REQUIRE(encoder.saveBC7(image, direct));
	CHECK(Blob{ direct } == expected);
}

TEST_CASE("BCnEncoder.files_and_mipmap_headers")
{
	const BCnEncoder encoder;
	const Image image{ 12, 8, Color{ 33, 64, 95, 128 } };
	const auto path = Test::OutputPath(U"bcn/levels.dds");
	for (const auto& bc : Encoders)
	{
		CAPTURE(bc.format.value());
		const Blob base = bc.encode(encoder, image, GenerateMipmaps::No);
		const Blob chain = bc.encode(encoder, image, GenerateMipmaps::Yes);
		const size_t header = static_cast<size_t>(bc.headerBytes);
		REQUIRE(base.size() == (header + bc.format.packedDataSize(image.size())));
		REQUIRE(chain.size() > base.size());
		CHECK(chain.slice(header, base.size() - header) == base.slice(header));
		for (const GenerateMipmaps mips : { GenerateMipmaps::No, GenerateMipmaps::Yes })
		{
			CAPTURE(mips.getBool());
			const Blob& bytes = (mips ? chain : base);
			// DDS_HEADER.dwCaps is at file offset 108, including the signature.
			constexpr uint32 TextureCap = 0x1000, ComplexCap = 0x8, MipmapCap = 0x400000;
			uint32 caps = 0;
			std::memcpy(&caps, bytes.data() + 108, sizeof(caps));
			CHECK(caps == (mips ? (TextureCap | ComplexCap | MipmapCap) : TextureCap));
			MemoryWriter writer;
			REQUIRE(bc.write(encoder, image, writer, mips));
			CHECK(writer.getBlob() == bytes);
			REQUIRE(bc.save(encoder, image, path, mips));
			CHECK(Blob{ path } == bytes);
		}
	}
}

TEST_CASE("BCnEncoder.invalid_input_preserves_destination")
{
	const ScopedLogSilencer silence;
	const BCnEncoder encoder;
	const Image valid{ 4, 4, Palette::White };
	const auto missing = Test::OutputPath(U"bcn/missing.dds");
	const auto existing = Test::OutputPath(U"bcn/existing.dds");
	const Blob original{ "original", 8 };
	REQUIRE(original.save(existing));
	const auto invalid = static_cast<BC7Preset>(255);
	MemoryWriter writer;
	CHECK_FALSE(encoder.encodeBC7(valid, writer, invalid));
	CHECK(writer.size() == 0);
	CHECK_FALSE(encoder.encodeBC7(valid, invalid));
	for (const auto& path : { missing, existing })
	{
		CAPTURE(path);
		for (const Size size : { Size{ 0, 0 }, Size{ 5, 4 }, Size{ 4, 5 } })
		{
			CAPTURE(size);
			const Image image{ size, Palette::White };
			CHECK_FALSE(image.save(path));
			CHECK_FALSE(encoder.save(image, path));
			for (const auto& bc : Encoders)
			{
				CAPTURE(bc.format.value());
				CHECK_FALSE(bc.save(encoder, image, path, GenerateMipmaps::No));
			}
		}
		CHECK_FALSE(encoder.saveBC7(valid, path, invalid));
	}
	CHECK_FALSE(FileSystem::Exists(missing));
	CHECK(Blob{ existing } == original);
}

TEST_CASE("BCnEncoder.empty_image")
{
	const BCnEncoder encoder;
	const Image empty;
	for (const auto& bc : Encoders)
	{
		CAPTURE(bc.format.value());
		for (const GenerateMipmaps mipmaps : { GenerateMipmaps::No, GenerateMipmaps::Yes })
		{
			CAPTURE(mipmaps.getBool());
			Test::LimitedWriter writer{ 0 };
			CHECK_FALSE(bc.write(encoder, empty, writer, mipmaps));
			CHECK(writer.shortWrites == 0);
			CHECK_FALSE(bc.encode(encoder, empty, mipmaps));
		}
	}
}

TEST_CASE("BCnEncoder.short_write")
{
	const BCnEncoder encoder;
	const Image source{ Size{ 8, 8 }, Arg::generator = [](const int32 x, const int32 y)
		{
			return Color{ (x * 32), (y * 32), ((x + y) * 16) };
		} };
	for (const auto& bc : Encoders)
	{
		CAPTURE(bc.format.value());
		for (const GenerateMipmaps mipmaps : { GenerateMipmaps::No, GenerateMipmaps::Yes })
		{
			CAPTURE(mipmaps.getBool());
			// Four blocks at 8x8, then one each at 4x4, 2x2, and 1x1.
			const int64 blocks = (mipmaps ? 7 : 4);
			const Blob dds = bc.encode(encoder, source, mipmaps);
			REQUIRE(dds.ssize() == (bc.headerBytes + blocks * bc.blockBytes));
			Test::LimitedWriter complete{ dds.ssize() };
			CHECK(bc.write(encoder, source, complete, mipmaps));
			CHECK(complete.getBlob() == dds);
			CHECK(complete.shortWrites == 0);
			const BCnData native = BCnDecoder{}.decodeNative(std::make_unique<MemoryViewReader>(dds.data(), dds.size()), false);
			REQUIRE(native);
			CHECK(native.format == bc.format);
			CHECK(native.size == source.size());
			CHECK(native.textures.size() == (mipmaps ? 4u : 1u));

			const auto checkShortWrite = [&](const int64 capacity)
			{
				CAPTURE(capacity);
				Test::LimitedWriter writer{ capacity };
				CHECK_FALSE(bc.write(encoder, source, writer, mipmaps));
				CHECK(writer.shortWrites == 1);
				CHECK(writer.getBlob() == dds.slice(0, static_cast<size_t>(capacity)));
			};

			checkShortWrite(0);
			checkShortWrite(3); // In the DDS signature.
			checkShortWrite(DDSHeaderBytes - 1);
			if (bc.headerBytes > DDSHeaderBytes)
			{
				checkShortWrite(bc.headerBytes - 1);
			}
			for (int64 block = 1; block <= blocks; ++block)
			{
				checkShortWrite(bc.headerBytes + block * bc.blockBytes - 1);
			}
		}
	}
}

TEST_CASE("BCnEncoder.buffer_boundary")
{
	// A complete 4 KiB batch followed by a partial batch.
	const Image image{ 132, 64, Palette::White };
	const BCnEncoder encoder;
	const Blob expected = encoder.encodeBC4(image, GenerateMipmaps::No);
	REQUIRE(expected.ssize() == (DDSHeaderBytes + 33 * 16 * 8));

	for (const int64 limit : { DDSHeaderBytes + 4095, DDSHeaderBytes + 4096, DDSHeaderBytes + 4097 })
	{
		Test::LimitedWriter writer{ limit };
		CHECK_FALSE(encoder.encodeBC4(image, writer, GenerateMipmaps::No));
		CHECK(writer.shortWrites == 1);
		CHECK(writer.getBlob() == expected.slice(0, static_cast<size_t>(limit)));
	}
}

TEST_CASE("BCnEncoder.data_channels_ignore_alpha_in_mips")
{
	const BCnEncoder encoder;
	const Image rgb{ 8, 8, Color{ 213, 81, 0, 255 } };
	const Image rg{ 8, 8, Color{ 213, 81, 0, 0 } };
	const Blob reference = encoder.encodeBC5(rgb);
	REQUIRE(reference);
	CHECK(encoder.encodeBC5(rg) == reference);
}

TEST_CASE("BCnEncoder.alpha_mipmaps")
{
	Image source{ 8, 8, Color{ 0, 0 } };
	source(0, 0, 1, 8).fill(Color{ 0 });
	source(1, 0, 1, 8).fill(Color{ 255 });
	const Image raw = ImageProcessing::ResizeChannels(source, Size{ 4, 4 });
	const Image pma = ImageProcessing::Resize(source, Size{ 4, 4 });
	REQUIRE(raw[0, 1].r > raw[0, 1].a);

	const BCnEncoder encoder;
	const auto check = [&](const Blob& chain, const Blob& level, const size_t headerBytes)
	{
		REQUIRE(level.size() == (headerBytes + 16));
		REQUIRE(chain.size() >= (headerBytes + 5 * 16));
		CHECK(chain.slice(headerBytes + 4 * 16, 16) == level.slice(headerBytes));
	};
	check(encoder.encodeBC3(source), encoder.encodeBC3(pma, GenerateMipmaps::No), DDSHeaderBytes);
	check(encoder.encodeBC7(source), encoder.encodeBC7(pma, GenerateMipmaps::No), (DDSHeaderBytes + DX10HeaderBytes));
	check(encoder.encodeBC3(source, GenerateMipmaps::Yes, IsAlphaPremultiplied::No),
		encoder.encodeBC3(raw, GenerateMipmaps::No), DDSHeaderBytes);
	check(encoder.encode(source, IsAlphaPremultiplied::No),
		encoder.encodeBC7(raw, GenerateMipmaps::No), (DDSHeaderBytes + DX10HeaderBytes));
}

TEST_CASE("BCnEncoder.bc7_presets")
{
	const BCnEncoder encoder;
	const BCnDecoder decoder;
	const Image source{ Size{ 12, 4 }, Arg::generator = [](const int32 x, const int32 y)
		{
			if (x < 4) // Opaque ramp sensitive to mode 6 endpoint parity.
			{
				return Color{ (12 + 2 * x + 8 * y) };
			}
			if (x < 8) // Only the last pixel in this block has alpha below 255.
			{
				return (((x == 7) && (y == 3)) ? Color::Zero() : Color{ 64, 128, 192 });
			}
			const int32 level = (20 + (x - 8) + 4 * y);
			return Color{ level, level }; // Exactly representable translucent ramp.
		} };

	const Blob defaultBase = encoder.encodeBC7(source, GenerateMipmaps::No);
	const auto path = Test::OutputPath(U"bcn/presets.dds");
	constexpr size_t HeaderBytes = (DDSHeaderBytes + DX10HeaderBytes);
	for (const auto preset : { BC7Preset::PreferSpeed, BC7Preset::PreferQuality })
	{
		CAPTURE(FromEnum(preset));
		const Blob base = encoder.encodeBC7(source, preset, GenerateMipmaps::No);
		REQUIRE(base.size() == (HeaderBytes + 3 * 16));
		const Blob chain = encoder.encodeBC7(source, preset);
		MemoryWriter writer;
		REQUIRE(encoder.encodeBC7(source, writer, preset, GenerateMipmaps::No));
		CHECK(writer.extractBlob() == base);
		REQUIRE(encoder.saveBC7(source, path, preset, GenerateMipmaps::No));
		CHECK(Blob{ path } == base);
		REQUIRE(encoder.encodeBC7(source, writer, preset));
		CHECK(writer.getBlob() == chain);
		REQUIRE(encoder.saveBC7(source, path, preset));
		CHECK(Blob{ path } == chain);

		const BCnData native = decoder.decodeNative(std::make_unique<MemoryViewReader>(chain.data(), chain.size()), false);
		REQUIRE(native.format == TextureFormat::BC7_RGBA_Unorm);
		REQUIRE(native.size == source.size());
		REQUIRE(native.textures.size() == 4); // 12x4 -> 6x2 -> 3x1 -> 1x1.
		CHECK(native.textures[0] == base.slice(HeaderBytes));
		const Image mip = ImageProcessing::Resize(source, Size{ 6, 2 });
		const Image padded{ Size{ 8, 4 }, Arg::generator = [&](const int32 x, const int32 y)
			{
				return mip[Min(y, 1)][Min(x, 5)];
			} };
		CHECK(native.textures[1] == encoder.encodeBC7(padded, preset, GenerateMipmaps::No).slice(HeaderBytes));

		const Image decoded = decoder.decode(std::make_unique<MemoryViewReader>(base.data(), base.size()), {}, PremultiplyAlpha::No);
		REQUIRE(decoded.size() == source.size());
		CHECK(decoded[3][7] == Color::Zero());
		CHECK(decoded[3][6].a >= 254);
		for (int32 y = 0; y < 4; ++y)
		{
			for (int32 x = 8; x < 12; ++x)
			{
				CHECK(decoded[y][x] == source[y][x]);
			}
		}
		if (preset == BC7Preset::PreferSpeed)
		{
			CHECK(base == defaultBase);
			CHECK(chain == encoder.encodeBC7(source));
			for (int32 y = 0; y < 4; ++y)
			{
				for (int32 x = 0; x < 4; ++x)
				{
					CHECK(decoded[y][x].a == 255);
				}
			}
		}
		else
		{
			CHECK(base != defaultBase);
		}
	}
}

TEST_CASE("BCnEncoder.bc7_preset_write_failures")
{
	const BCnEncoder encoder;
	const Image misaligned{ 6, 4, Palette::White };
	const Image valid{ 4, 4, Palette::White };
	for (const auto preset : { BC7Preset::PreferSpeed, BC7Preset::PreferQuality })
	{
		CAPTURE(FromEnum(preset));
		Test::LimitedWriter rejected{ 0 };
		CHECK_FALSE(encoder.encodeBC7(misaligned, rejected, preset));
		CHECK(rejected.shortWrites == 0);
		CHECK_FALSE(encoder.encodeBC7(misaligned, preset));

		Test::LimitedWriter partialBlock{ DDSHeaderBytes + DX10HeaderBytes + 15 };
		CHECK_FALSE(encoder.encodeBC7(valid, partialBlock, preset, GenerateMipmaps::No));
		CHECK(partialBlock.shortWrites == 1);
	}
}

namespace
{
	void PrintBaseQuality(const Image& source, const Image& decoded, const bool sprite)
	{
		const auto onWhite = [](const Color pixel)
		{
			const int32 white = (255 - pixel.a); // RGB is already premultiplied.
			return Vec3{ Min(255, pixel.r + white), Min(255, pixel.g + white), Min(255, pixel.b + white) };
		};
		double squaredError = 0.0;
		size_t maskFlips = 0;
		for (size_t i = 0; i < source.pixelCount(); ++i)
		{
			const Color a = source.data()[i], b = decoded.data()[i];
			if (sprite)
			{
				squaredError += onWhite(a).distanceFromSq(onWhite(b));
				maskFlips += ((a.a >= 128) != (b.a >= 128));
			}
			else
			{
				const double delta = (0.2126 * (a.r - b.r) + 0.7152 * (a.g - b.g) + 0.0722 * (a.b - b.b));
				squaredError += (delta * delta);
			}
		}
		const size_t samples = (source.pixelCount() * (sprite ? 3 : 1));
		const double psnr = (squaredError == 0.0) ? std::numeric_limits<double>::infinity()
			: (10.0 * std::log10(255.0 * 255.0 * static_cast<double>(samples) / squaredError));
		std::cout << (sprite ? " base_white_rgb_psnr_dB=" : " base_y709_psnr_dB=") << psnr;
		if (sprite)
		{
			std::cout << " base_alpha128_flips=" << maskFlips;
		}
	}
}

TEST_CASE("BCnEncoder.benchmark.presets", "[.benchmark]")
{
	using Clock = std::chrono::steady_clock;
	const BCnEncoder encoder;
	for (const bool sprite : { false, true })
	{
		const FilePathView path = sprite ? U"example/siv3d-kun.png" : U"example/windmill.png";
		const Image source = PNGDecoder{}.decode(path, PremultiplyAlpha::Yes);
		REQUIRE(source);
		for (const BC7Preset preset : { BC7Preset::PreferSpeed, BC7Preset::PreferQuality })
		{
			for (const GenerateMipmaps mips : { GenerateMipmaps::No, GenerateMipmaps::Yes })
			{
				const Blob warmup = encoder.encodeBC7(source, preset, mips);
				REQUIRE(warmup);
				std::array<double, 5> times;
				for (double& ms : times)
				{
					const auto start = Clock::now();
					const Blob dds = encoder.encodeBC7(source, preset, mips);
					ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
					REQUIRE(dds.size() == warmup.size());
				}
				std::ranges::sort(times);
				std::cout << path.toUTF8() << ' ' << (preset == BC7Preset::PreferSpeed ? "PreferSpeed" : "PreferQuality")
					<< " mips=" << mips.getBool() << " median_ms=" << times[times.size() / 2];
				if (not mips)
				{
					const Image decoded = BCnDecoder{}.decode(std::make_unique<MemoryViewReader>(warmup.data(), warmup.size()), {}, PremultiplyAlpha::No);
					REQUIRE(decoded.size() == source.size());
					PrintBaseQuality(source, decoded, sprite);
				}
				std::cout << '\n';
			}
		}
	}
}
