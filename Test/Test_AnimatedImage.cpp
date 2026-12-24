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

# include "CodecIOTest.hpp"

namespace
{
	class OneByteReader final : public IReader
	{
	public:

		OneByteReader(const uint8* const data, const size_t size) noexcept
			: m_data{ data }
			, m_size{ static_cast<int64>(size) } {}

		[[nodiscard]]
		bool supportsLookahead() const noexcept override
		{
			return false;
		}

		[[nodiscard]]
		bool isOpen() const noexcept override
		{
			return true;
		}

		[[nodiscard]]
		int64 size() const override
		{
			return m_size;
		}

		[[nodiscard]]
		int64 getPos() const override
		{
			return m_pos;
		}

		int64 setPos(const int64 pos) override
		{
			if (pos == m_pos)
			{
				return m_pos;
			}

			return -1;
		}

		int64 skip(const int64 offset) override
		{
			if ((offset < 0) || ((m_size - m_pos) < offset))
			{
				return -1;
			}

			m_pos += offset;
			return m_pos;
		}

		int64 read(void* const dst, const int64 size) override
		{
			if ((size <= 0) || (m_size <= m_pos))
			{
				return 0;
			}

			std::memcpy(dst, (m_data + m_pos), 1);
			++m_pos;
			return 1;
		}

		int64 read(void*, int64, int64) override
		{
			return 0;
		}

		int64 lookahead(void*, int64) const override
		{
			return 0;
		}

		int64 lookahead(void*, int64, int64) const override
		{
			return 0;
		}

	private:

		const uint8* m_data = nullptr;

		int64 m_size = 0;

		int64 m_pos = 0;
	};

	static constexpr std::array<uint8, 85> AnimatedGIF =
	{
		'G', 'I', 'F', '8', '9', 'a',
		0x02, 0x00, 0x01, 0x00, 0xF0, 0x00, 0x00,
		0xFF, 0x00, 0x00, 0x00, 0x00, 0xFF,
		0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0',
		0x03, 0x01, 0x02, 0x00, 0x00,
		0x21, 0xF9, 0x04, 0x04, 0x0A, 0x00, 0x00, 0x00,
		0x2C, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00,
		0x02, 0x02, 0x04, 0x51, 0x00,
		0x21, 0xF9, 0x04, 0x04, 0x14, 0x00, 0x00, 0x00,
		0x2C, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00,
		0x02, 0x02, 0x0C, 0x53, 0x00,
		0x3B,
	};

	static constexpr std::array<uint8, 196> AnimatedPNG =
	{
		0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
		0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0xF4, 0x22, 0x7F,
		0x8A, 0x00, 0x00, 0x00, 0x08, 0x61, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
		0x03, 0x6A, 0x84, 0xC2, 0xCA, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x0A, 0x00, 0x00, 0xF9, 0x29, 0xB6, 0x79, 0x00, 0x00, 0x00, 0x0E, 0x49,
		0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xF0, 0x1F, 0x84, 0x01, 0x11, 0xF7, 0x03,
		0xFD, 0xE3, 0xC5, 0xF5, 0xEF, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x0A, 0x01, 0x00, 0x5E, 0x39, 0x4E, 0x55, 0x00, 0x00, 0x00, 0x11, 0x66,
		0x64, 0x41, 0x54, 0x00, 0x00, 0x00, 0x02, 0x78, 0x9C, 0x63, 0x60, 0x60, 0xF8, 0xFF, 0x1F, 0x00,
		0x03, 0x02, 0x01, 0xFF, 0xF5, 0x7B, 0xA5, 0xD7, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44,
		0xAE, 0x42, 0x60, 0x82,
	};

	static constexpr std::array<uint8, 328> CompositedPNG =
	{
		0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
		0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0xF4, 0x22, 0x7F,
		0x8A, 0x00, 0x00, 0x00, 0x08, 0x61, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
		0x03, 0xE5, 0xC4, 0x37, 0x6A, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x0A, 0x00, 0x00, 0xF9, 0x29, 0xB6, 0x79, 0x00, 0x00, 0x00, 0x0E, 0x49,
		0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xF0, 0x1F, 0x84, 0x01, 0x11, 0xF7, 0x03,
		0xFD, 0xE3, 0xC5, 0xF5, 0xEF, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x02, 0x00, 0x0A, 0x01, 0x00, 0x5E, 0x39, 0x4E, 0x55, 0x00, 0x00, 0x00, 0x11, 0x66,
		0x64, 0x41, 0x54, 0x00, 0x00, 0x00, 0x02, 0x78, 0x9C, 0x63, 0x60, 0x60, 0xF8, 0xFF, 0x1F, 0x00,
		0x03, 0x02, 0x01, 0xFF, 0xF5, 0x7B, 0xA5, 0xD7, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C,
		0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x0A, 0x02, 0x01, 0x13, 0x6B, 0x08, 0x99, 0x00, 0x00,
		0x00, 0x11, 0x66, 0x64, 0x41, 0x54, 0x00, 0x00, 0x00, 0x04, 0x78, 0x9C, 0x63, 0x60, 0xF8, 0xCF,
		0xD0, 0x00, 0x00, 0x03, 0x82, 0x01, 0x80, 0x19, 0x06, 0xDA, 0x35, 0x00, 0x00, 0x00, 0x1A, 0x66,
		0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x0A, 0x00, 0x00, 0xC8, 0x3E, 0x2B,
		0x27, 0x00, 0x00, 0x00, 0x0F, 0x66, 0x64, 0x41, 0x54, 0x00, 0x00, 0x00, 0x06, 0x78, 0x9C, 0x63,
		0xF8, 0x0F, 0x04, 0x00, 0x09, 0xFB, 0x03, 0xFD, 0x7E, 0xF9, 0x9D, 0xCB, 0x00, 0x00, 0x00, 0x00,
		0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82,
	};

	// 2x4 RGBA8 with Up filters. Frame 2 draws a 1x3 green strip with RESTORE_PREVIOUS.
	static constexpr std::array<uint8, 274> FilteredPNG =
	{
		0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
		0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x08, 0x06, 0x00, 0x00, 0x00, 0xA4, 0xEF, 0xEE,
		0x39, 0x00, 0x00, 0x00, 0x08, 0x61, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
		0x00, 0xCE, 0xED, 0xBA, 0xC0, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x0A, 0x00, 0x00, 0xCA, 0xAE, 0x08, 0xF2, 0x00, 0x00, 0x00, 0x14, 0x49,
		0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xF0, 0x1F, 0x84, 0x99, 0x18, 0xA0, 0x00,
		0x93, 0x01, 0x00, 0x7E, 0x12, 0x04, 0x03, 0x42, 0xBC, 0x67, 0x81, 0x00, 0x00, 0x00, 0x1A, 0x66,
		0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x0A, 0x02, 0x00, 0x3C, 0x45, 0xDD,
		0x63, 0x00, 0x00, 0x00, 0x16, 0x66, 0x64, 0x41, 0x54, 0x00, 0x00, 0x00, 0x02, 0x78, 0x9C, 0x63,
		0x60, 0xF8, 0xCF, 0xF0, 0x9F, 0x89, 0x01, 0x08, 0xC0, 0x04, 0x00, 0x18, 0x15, 0x02, 0x03, 0x8B,
		0xAC, 0xE5, 0xB8, 0x00, 0x00, 0x00, 0x1A, 0x66, 0x63, 0x54, 0x4C, 0x00, 0x00, 0x00, 0x03, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00,
		0x01, 0x00, 0x0A, 0x00, 0x00, 0x1D, 0x72, 0x13, 0x70, 0x00, 0x00, 0x00, 0x11, 0x66, 0x64, 0x41,
		0x54, 0x00, 0x00, 0x00, 0x04, 0x78, 0x9C, 0x63, 0x60, 0x60, 0xF8, 0xFF, 0x1F, 0x00, 0x03, 0x02,
		0x01, 0xFF, 0x0D, 0xB9, 0xEE, 0x61, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42,
		0x60, 0x82,
	};

	template <size_t Size>
	[[nodiscard]]
	static std::unique_ptr<IReader> MakeReader(const std::array<uint8, Size>& bytes)
	{
		return std::make_unique<MemoryReader>(bytes.data(), bytes.size());
	}
}

TEST_CASE("GIFDecoder")
{
	GIFDecoder decoder;
	uint8 header[IImageDecoder::RequiredHeaderBytes]{};
	std::memcpy(header, AnimatedGIF.data(), sizeof(header));

	CHECK((decoder.name()) == (U"GIF"));
	CHECK((decoder.imageFormat()) == (ImageFormat::GIF));
	CHECK(decoder.isHeader(header));

	MemoryReader infoReader{ AnimatedGIF.data(), AnimatedGIF.size() };
	const Optional<ImageInfo> info = decoder.getImageInfo(infoReader);
	REQUIRE(info);
	CHECK((info->size) == (Size{ 2, 1 }));
	CHECK((info->imageFormat) == (ImageFormat::GIF));
	CHECK(info->isAnimated);
	CHECK((infoReader.getPos()) == (0));

	Blob packed{ "PACK", 4 };
	packed.append(AnimatedGIF.data(), AnimatedGIF.size());
	Test::ChunkedReader chunked{ packed, packed.ssize() };
	REQUIRE(chunked.setPos(4) == 4);
	const auto chunkedInfo = decoder.getImageInfo(chunked);
	REQUIRE(chunkedInfo);
	CHECK(chunkedInfo->isAnimated);
	CHECK(chunked.getPos() == 4);

	auto staticGIF = AnimatedGIF;
	staticGIF[61] = 0x3B;
	MemoryReader staticInfoReader{ staticGIF.data(), 62 };
	const Optional<ImageInfo> staticInfo = decoder.getImageInfo(staticInfoReader);
	REQUIRE(staticInfo);
	CHECK_FALSE(staticInfo->isAnimated);
	CHECK((staticInfoReader.getPos()) == (0));

	const Image image = decoder.decode(
		MakeReader(AnimatedGIF),
		{},
		PremultiplyAlpha::No);
	REQUIRE(image);
	CHECK((image.size()) == (Size{ 2, 1 }));
	CHECK((image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((image[0][1]) == (Color{ 255, 0, 0 }));

	const Image shortReads = decoder.decode(
		std::make_unique<OneByteReader>(
			AnimatedGIF.data(),
			AnimatedGIF.size()),
		{},
		PremultiplyAlpha::No);
	REQUIRE(shortReads);
	CHECK((shortReads.size()) == (Size{ 2, 1 }));
}

TEST_CASE("PNGDecoder animated image info")
{
	PNGDecoder decoder;
	uint8 header[IImageDecoder::RequiredHeaderBytes]{};
	std::memcpy(header, AnimatedPNG.data(), sizeof(header));

	CHECK((decoder.name()) == (U"PNG"));
	CHECK((decoder.imageFormat()) == (ImageFormat::PNG));
	CHECK(decoder.isHeader(header));

	MemoryReader infoReader{ AnimatedPNG.data(), AnimatedPNG.size() };
	const Optional<ImageInfo> info = decoder.getImageInfo(infoReader);
	REQUIRE(info);
	CHECK((info->size) == (Size{ 2, 1 }));
	CHECK((info->imageFormat) == (ImageFormat::PNG));
	CHECK(info->isAnimated);
	CHECK((infoReader.getPos()) == (0));

	auto singleFrameAPNG = AnimatedPNG;
	singleFrameAPNG[44] = 0x01;
	MemoryReader singleFrameInfoReader{
		singleFrameAPNG.data(),
		singleFrameAPNG.size()
	};
	const Optional<ImageInfo> singleFrameInfo =
		decoder.getImageInfo(singleFrameInfoReader);
	REQUIRE(singleFrameInfo);
	CHECK_FALSE(singleFrameInfo->isAnimated);
	CHECK((singleFrameInfoReader.getPos()) == (0));

	auto staticPNG = AnimatedPNG;
	std::memcpy((staticPNG.data() + 37), "tEXt", 4);
	MemoryReader staticInfoReader{ staticPNG.data(), staticPNG.size() };
	const Optional<ImageInfo> staticInfo = decoder.getImageInfo(staticInfoReader);
	REQUIRE(staticInfo);
	CHECK_FALSE(staticInfo->isAnimated);
	CHECK((staticInfoReader.getPos()) == (0));
}

TEST_CASE("DecodeAnimatedImage GIF")
{
	const AnimatedImageDecodeResult result = DecodeAnimatedImage(MakeReader(AnimatedGIF));
	REQUIRE(result);
	CHECK((result.image.size()) == (size_t{ 2 }));
	CHECK((result.image.playCount) == (uint32{ 3 }));
	CHECK((result.image.frames[0].duration.count()) == (Test::Approx(0.1)));
	CHECK((result.image.frames[1].duration.count()) == (Test::Approx(0.2)));
	CHECK((result.image.frames[0].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((result.image.frames[1].image[0][0]) == (Color{ 0, 0, 255 }));

	const AnimatedImageDecodeResult shortReads = DecodeAnimatedImage(
		std::make_unique<OneByteReader>(
			AnimatedGIF.data(),
			AnimatedGIF.size()));
	REQUIRE(shortReads);
	CHECK((shortReads.image.size()) == (size_t{ 2 }));

	AnimatedImageDecodeOptions frameLimit;
	frameLimit.maxFrames = 1;
	const AnimatedImageDecodeResult limited = DecodeAnimatedImage(
		MakeReader(AnimatedGIF),
		frameLimit);
	CHECK_FALSE(limited);
	CHECK((limited.error) == (AnimatedImageDecodeError::TooManyFrames));
	CHECK(limited.image.isEmpty());

	AnimatedImageDecodeOptions workingMemoryLimit;
	workingMemoryLimit.maxWorkingMemoryBytes = 1;
	const AnimatedImageDecodeResult workingMemoryLimited = DecodeAnimatedImage(
		MakeReader(AnimatedGIF),
		workingMemoryLimit);
	CHECK_FALSE(workingMemoryLimited);
	CHECK((workingMemoryLimited.error) == (AnimatedImageDecodeError::WorkingMemoryLimitExceeded));
	CHECK(workingMemoryLimited.image.isEmpty());

	const AnimatedImageDecodeResult invalid = DecodeAnimatedImage(
		std::make_unique<MemoryReader>(
			AnimatedGIF.data(),
			(AnimatedGIF.size() - 5)));
	CHECK_FALSE(invalid);
}

TEST_CASE("DecodeAnimatedImage APNG")
{
	const AnimatedImageDecodeResult result = DecodeAnimatedImage(MakeReader(AnimatedPNG));
	REQUIRE(result);
	CHECK((result.image.size()) == (size_t{ 2 }));
	CHECK((result.image.playCount) == (uint32{ 3 }));
	CHECK((result.image.frames[0].duration.count()) == (Test::Approx(0.1)));
	CHECK((result.image.frames[1].duration.count()) == (Test::Approx(0.2)));
	CHECK((result.image.frames[0].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((result.image.frames[0].image[0][1]) == (Color{ 255, 0, 0 }));
	CHECK((result.image.frames[1].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((result.image.frames[1].image[0][1]) == (Color{ 0, 0, 255 }));

	const AnimatedImageDecodeResult shortReads = DecodeAnimatedImage(
		std::make_unique<OneByteReader>(
			AnimatedPNG.data(),
			AnimatedPNG.size()));
	REQUIRE(shortReads);
	CHECK((shortReads.image.size()) == (size_t{ 2 }));

	const AnimatedImageDecodeResult composited = DecodeAnimatedImage(MakeReader(CompositedPNG));
	REQUIRE(composited);
	REQUIRE((composited.image.size()) == (size_t{ 4 }));
	CHECK((composited.image.frames[0].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((composited.image.frames[1].image[0][1]) == (Color{ 0, 0, 255 }));
	CHECK((composited.image.frames[2].image[0][0]) == (Color{ 127, 128, 0 }));
	CHECK((composited.image.frames[2].image[0][1]) == (Color{ 0, 0 }));
	CHECK((composited.image.frames[3].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((composited.image.frames[3].image[0][1]) == (Color{ 255, 255, 255 }));

	auto consecutiveRestorePreviousPNG = CompositedPNG;
	consecutiveRestorePreviousPNG[149] = 2;
	consecutiveRestorePreviousPNG[151] = 0x75;
	consecutiveRestorePreviousPNG[152] = 0x14;
	consecutiveRestorePreviousPNG[153] = 0x1D;
	consecutiveRestorePreviousPNG[154] = 0x96;
	const AnimatedImageDecodeResult consecutiveRestorePrevious =
		DecodeAnimatedImage(MakeReader(consecutiveRestorePreviousPNG));
	REQUIRE(consecutiveRestorePrevious);
	REQUIRE((consecutiveRestorePrevious.image.size()) == (size_t{ 4 }));
	CHECK((consecutiveRestorePrevious.image.frames[2].image[0][0]) == (Color{ 127, 128, 0 }));
	CHECK((consecutiveRestorePrevious.image.frames[2].image[0][1]) == (Color{ 255, 0, 0 }));
	CHECK((consecutiveRestorePrevious.image.frames[3].image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((consecutiveRestorePrevious.image.frames[3].image[0][1]) == (Color{ 255, 255, 255 }));

	auto staticPNG = AnimatedPNG;
	std::memcpy((staticPNG.data() + 37), "tEXt", 4);
	const AnimatedImageDecodeResult notAnimated = DecodeAnimatedImage(MakeReader(staticPNG));
	CHECK_FALSE(notAnimated);
	CHECK((notAnimated.error) == (AnimatedImageDecodeError::NotAnimated));

	auto interlacedPNG = AnimatedPNG;
	interlacedPNG[28] = 1;
	interlacedPNG[29] = 0x83;
	interlacedPNG[30] = 0x25;
	interlacedPNG[31] = 0x4F;
	interlacedPNG[32] = 0x1C;
	const AnimatedImageDecodeResult interlaced = DecodeAnimatedImage(MakeReader(interlacedPNG));
	CHECK_FALSE(interlaced);
	CHECK((interlaced.error) == (AnimatedImageDecodeError::UnsupportedFeature));

	AnimatedImageDecodeOptions byteLimit;
	byteLimit.maxDecodedBytes = 8;
	const AnimatedImageDecodeResult limited = DecodeAnimatedImage(
		MakeReader(AnimatedPNG),
		byteLimit);
	CHECK_FALSE(limited);
	CHECK((limited.error) == (AnimatedImageDecodeError::DecodedBytesLimitExceeded));
	CHECK(limited.image.isEmpty());

	AnimatedImageDecodeOptions frameLimit;
	frameLimit.maxFrames = 1;
	const AnimatedImageDecodeResult tooManyFrames = DecodeAnimatedImage(
		MakeReader(AnimatedPNG),
		frameLimit);
	CHECK_FALSE(tooManyFrames);
	CHECK((tooManyFrames.error) == (AnimatedImageDecodeError::TooManyFrames));
	CHECK(tooManyFrames.image.isEmpty());
}

TEST_CASE("DecodeAnimatedImage APNG working memory")
{
	const auto full = DecodeAnimatedImage(MakeReader(FilteredPNG));
	REQUIRE(full);
	REQUIRE((full.image.size()) == (size_t{ 3 }));
	CHECK((full.image.frames[0].image) == (Image{ 2, 4, Color{ 255, 0, 0 } }));
	CHECK((full.image.frames[1].image[3][1]) == (Color{ 0, 255, 0 }));
	CHECK((full.image.frames[2].image[3][1]) == (Color{ 255, 0, 0 }));
	CHECK((full.image.frames[2].image[3][0]) == (Color{ 0, 0, 255 }));

	// Input, canvas and output, plus one filter byte per RGBA row in the work buffer.
	constexpr uint64 BaseBytes = (64 * 1024 + 2 * 2 * 4 * sizeof(Color));
	constexpr uint64 RowBytes = (1 + 2 * sizeof(Color));
	constexpr uint64 RestoreBytes = (3 * sizeof(Color));
	constexpr uint64 MinimumBytes = (BaseBytes + 2 * RowBytes);

	AnimatedImageDecodeOptions options;
	options.maxWorkingMemoryBytes = (MinimumBytes + RestoreBytes);
	const auto compact = DecodeAnimatedImage(MakeReader(FilteredPNG), options);
	REQUIRE(compact);
	REQUIRE((compact.image.size()) == (full.image.size()));

	for (size_t i = 0; i < full.image.size(); ++i)
	{
		CHECK((compact.image.frames[i].image) == (full.image.frames[i].image));
	}

	options.maxWorkingMemoryBytes = (MinimumBytes + RestoreBytes - 1);
	const auto limited = DecodeAnimatedImage(MakeReader(FilteredPNG), options);
	CHECK((limited.error) == (AnimatedImageDecodeError::WorkingMemoryLimitExceeded));
	CHECK(limited.image.isEmpty());

	// Four rows fit initially. Saving the strip for frame 2 leaves room for only two.
	options.maxWorkingMemoryBytes = (BaseBytes + 4 * RowBytes);
	AnimatedImageReader reader{
		std::make_unique<OneByteReader>(FilteredPNG.data(), FilteredPNG.size()), options
	};
	REQUIRE(reader);
	AnimatedImageFrame frame;

	for (const auto& expected : full.image.frames)
	{
		REQUIRE((reader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
		CHECK((frame.image) == (expected.image));
	}

	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::EndOfStream));

	options.maxWorkingMemoryBytes = MinimumBytes;
	REQUIRE(reader.open(MakeReader(FilteredPNG), options));
	REQUIRE((reader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image) == (full.image.frames[0].image));
	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::Error));
	CHECK((reader.error()) == (AnimatedImageDecodeError::WorkingMemoryLimitExceeded));

	options.maxWorkingMemoryBytes = (MinimumBytes - 1);
	CHECK_FALSE(reader.open(MakeReader(FilteredPNG), options));
	CHECK((reader.error()) == (AnimatedImageDecodeError::WorkingMemoryLimitExceeded));
}

TEST_CASE("GetAnimatedImageInfo")
{
	const Optional<AnimatedImageInfo> gif = GetAnimatedImageInfo(
		std::make_unique<OneByteReader>(
			AnimatedGIF.data(),
			AnimatedGIF.size()));
	REQUIRE(gif);
	CHECK((gif->imageSize) == (Size{ 2, 1 }));
	CHECK((gif->frameCount) == (size_t{ 2 }));
	CHECK((gif->duration.count()) == (Test::Approx(0.3)));
	CHECK((gif->playCount) == (uint32{ 3 }));

	const Optional<AnimatedImageInfo> apng = GetAnimatedImageInfo(
		std::make_unique<OneByteReader>(
			AnimatedPNG.data(),
			AnimatedPNG.size()));
	REQUIRE(apng);
	CHECK((apng->imageSize) == (Size{ 2, 1 }));
	CHECK((apng->frameCount) == (size_t{ 2 }));
	CHECK((apng->duration.count()) == (Test::Approx(0.3)));
	CHECK((apng->playCount) == (uint32{ 3 }));

	auto staticPNG = AnimatedPNG;
	std::memcpy((staticPNG.data() + 37), "tEXt", 4);
	CHECK_FALSE(GetAnimatedImageInfo(MakeReader(staticPNG)));
	CHECK_FALSE(GetAnimatedImageInfo(
		std::make_unique<MemoryReader>(
			AnimatedGIF.data(),
			(AnimatedGIF.size() - 5))));

	const std::array<uint8, 8> invalidData{};
	CHECK_FALSE(GetAnimatedImageInfo(MakeReader(invalidData)));
}

TEST_CASE("AnimatedImageReader GIF")
{
	AnimatedImageReader empty;
	CHECK_FALSE(empty);
	CHECK((empty.imageSize()) == (Size{ 0, 0 }));
	CHECK((empty.playCount()) == (uint32{ 0 }));
	CHECK((empty.error()) == (AnimatedImageDecodeError::None));
	AnimatedImageFrame emptyFrame;
	CHECK((empty.readFrame(emptyFrame)) == (AnimatedImageReadStatus::Error));
	CHECK((empty.error()) == (AnimatedImageDecodeError::ReadError));
	empty.close();
	CHECK((empty.error()) == (AnimatedImageDecodeError::None));

	AnimatedImageReader reader{ MemoryReader{ AnimatedGIF.data(), AnimatedGIF.size() } };
	REQUIRE(reader);
	CHECK((reader.imageSize()) == (Size{ 2, 1 }));
	CHECK((reader.playCount()) == (uint32{ 3 }));
	CHECK((reader.error()) == (AnimatedImageDecodeError::None));

	AnimatedImageFrame frame;
	frame.image.resize(2, 1);
	const Color* const imageData = frame.image.data();
	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image.data()) == (imageData));
	CHECK((frame.duration.count()) == (Test::Approx(0.1)));
	CHECK((frame.image[0][0]) == (Color{ 255, 0, 0 }));

	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image.data()) == (imageData));
	CHECK((frame.duration.count()) == (Test::Approx(0.2)));
	CHECK((frame.image[0][0]) == (Color{ 0, 0, 255 }));

	const AnimatedImageReadResult end = reader.readFrame();
	CHECK_FALSE(end);
	CHECK((end.status) == (AnimatedImageReadStatus::EndOfStream));
	CHECK((end.error) == (AnimatedImageDecodeError::None));
	CHECK(reader);

	AnimatedImageReader valueReader{ MakeReader(AnimatedGIF) };
	const AnimatedImageReadResult first = valueReader.readFrame();
	REQUIRE(first);
	CHECK((first.status) == (AnimatedImageReadStatus::Frame));
	CHECK((first.error) == (AnimatedImageDecodeError::None));
	CHECK((first.frame.image[0][0]) == (Color{ 255, 0, 0 }));

	AnimatedImageReader movedReader{ std::move(valueReader) };
	CHECK_FALSE(valueReader);
	REQUIRE(movedReader);
	const AnimatedImageReadResult movedSecond = movedReader.readFrame();
	REQUIRE(movedSecond);
	CHECK((movedSecond.frame.image[0][0]) == (Color{ 0, 0, 255 }));
	CHECK(valueReader.open(
		MemoryReader{ AnimatedPNG.data(), AnimatedPNG.size() }));
	CHECK(valueReader);
	CHECK((valueReader.imageSize()) == (Size{ 2, 1 }));
	CHECK((valueReader.playCount()) == (uint32{ 3 }));

	AnimatedImageDecodeOptions streamByteLimit;
	streamByteLimit.maxDecodedBytes = 8;
	AnimatedImageReader byteLimitedReader{
		MakeReader(AnimatedGIF),
		streamByteLimit
	};
	REQUIRE(byteLimitedReader);
	CHECK((byteLimitedReader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((byteLimitedReader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((byteLimitedReader.readFrame(frame)) == (AnimatedImageReadStatus::EndOfStream));

	AnimatedImageDecodeOptions insufficientByteLimit;
	insufficientByteLimit.maxDecodedBytes = 7;
	AnimatedImageReader insufficientByteLimitedReader{
		MakeReader(AnimatedGIF),
		insufficientByteLimit
	};
	CHECK_FALSE(insufficientByteLimitedReader);
	CHECK((insufficientByteLimitedReader.error()) == (AnimatedImageDecodeError::DecodedBytesLimitExceeded));

	AnimatedImageDecodeOptions frameLimit;
	frameLimit.maxFrames = 1;
	AnimatedImageReader frameLimitedReader{
		MakeReader(AnimatedGIF),
		frameLimit
	};
	REQUIRE(frameLimitedReader);
	CHECK((frameLimitedReader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	const Color previousPixel = frame.image[0][0];
	CHECK((frameLimitedReader.readFrame(frame)) == (AnimatedImageReadStatus::Error));
	CHECK((frameLimitedReader.error()) == (AnimatedImageDecodeError::TooManyFrames));
	CHECK((frame.image[0][0]) == (previousPixel));
	CHECK_FALSE(frameLimitedReader);

	AnimatedImageReader truncated{
		std::make_unique<MemoryReader>(
			AnimatedGIF.data(),
			(AnimatedGIF.size() - 5))
	};
	REQUIRE(truncated);
	CHECK((truncated.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((truncated.readFrame(frame)) == (AnimatedImageReadStatus::Error));
	CHECK((truncated.error()) != (AnimatedImageDecodeError::None));
}

TEST_CASE("AnimatedImageReader APNG")
{
	AnimatedImageReader reader{
		std::make_unique<OneByteReader>(
			AnimatedPNG.data(),
			AnimatedPNG.size())
	};
	REQUIRE(reader);
	CHECK((reader.imageSize()) == (Size{ 2, 1 }));
	CHECK((reader.playCount()) == (uint32{ 3 }));

	AnimatedImageFrame frame;
	frame.image.resize(2, 1);
	const Color* const imageData = frame.image.data();
	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image.data()) == (imageData));
	CHECK((frame.image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((frame.image[0][1]) == (Color{ 255, 0, 0 }));

	const AnimatedImageReadResult second = reader.readFrame();
	REQUIRE(second);
	CHECK((second.frame.image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((second.frame.image[0][1]) == (Color{ 0, 0, 255 }));
	CHECK((reader.readFrame(frame)) == (AnimatedImageReadStatus::EndOfStream));

	AnimatedImageReader composited{ MakeReader(CompositedPNG) };
	REQUIRE(composited);
	CHECK((composited.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((composited.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image[0][1]) == (Color{ 0, 0, 255 }));
	CHECK((composited.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image[0][0]) == (Color{ 127, 128, 0 }));
	CHECK((frame.image[0][1]) == (Color{ 0, 0 }));
	CHECK((composited.readFrame(frame)) == (AnimatedImageReadStatus::Frame));
	CHECK((frame.image[0][0]) == (Color{ 255, 0, 0 }));
	CHECK((frame.image[0][1]) == (Color{ 255, 255, 255 }));
	CHECK((composited.readFrame(frame)) == (AnimatedImageReadStatus::EndOfStream));

	auto staticPNG = AnimatedPNG;
	std::memcpy((staticPNG.data() + 37), "tEXt", 4);
	AnimatedImageReader notAnimated{ MakeReader(staticPNG) };
	CHECK_FALSE(notAnimated);
	CHECK((notAnimated.error()) == (AnimatedImageDecodeError::NotAnimated));

	const std::array<uint8, 8> invalidData{};
	AnimatedImageReader invalid{ MakeReader(invalidData) };
	CHECK_FALSE(invalid);
	CHECK((invalid.error()) == (AnimatedImageDecodeError::InvalidFormat));
}
