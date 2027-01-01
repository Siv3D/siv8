//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include "Siv3DTest.hpp"
# include <array>
# include <limits>
# include <sstream>

namespace s3d::ImageDrawingTest
{
	struct DrawingMode
	{
		bool paint;
		IsAlphaPremultiplied premultiplied;
	};

	// overwrite() always uses the raw channels, irrespective of the alpha representation.
	inline constexpr DrawingMode DrawingModes[] = {
		{ false, IsAlphaPremultiplied::No },
		{ true, IsAlphaPremultiplied::No },
		{ true, IsAlphaPremultiplied::Yes },
	};

	inline Image Background(const Size size, const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
	{
		Image image{ size };
		size_t i = 0;
		for (auto& pixel : image)
		{
			pixel = Color{ uint8(i * 73), uint8(i * 31), uint8(i * 17), uint8(i * 23) };
			++i;
		}
		if (premultiplied) image.premultiplyAlpha();
		return image;
	}

	inline Image PremultipliedBackground(const Size size)
	{
		return Background(size, IsAlphaPremultiplied::Yes);
	}

	inline ImagePaintTarget StraightAlpha(Image& image) noexcept
	{
		return { image, IsAlphaPremultiplied::No };
	}

	// Independent scalar oracle, including byte rounding. Background() is straight alpha.
	// Do not use ImagePixel or ImageDraw to calculate reference results.
	inline Color Composite(const Color src, const Color dst, const uint8 coverage, const bool paint,
		const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
	{
		if (!paint)
		{
			const auto channel = [&](uint32 s, uint32 d) { return (s * coverage + d * (255 - coverage) + 127) / 255; };
			return Color{ channel(src.r, dst.r), channel(src.g, dst.g), channel(src.b, dst.b), channel(src.a, dst.a) };
		}
		const uint32 alpha = (src.a * coverage + 127) / 255;
		if (alpha == 0) return dst;
		if (premultiplied)
		{
			const auto channel = [&](uint32 s, uint32 d) { return (s * alpha + d * (255 - alpha) + 127) / 255; };
			return Color{ channel(src.r, dst.r), channel(src.g, dst.g), channel(src.b, dst.b), channel(255, dst.a) };
		}
		const uint32 denominator = alpha * 255 + dst.a * (255 - alpha);
		const auto channel = [&](uint32 s, uint32 d) { return (s * alpha * 255 + d * dst.a * (255 - alpha) + denominator / 2) / denominator; };
		return Color{ channel(src.r, dst.r), channel(src.g, dst.g), channel(src.b, dst.b), (denominator + 127) / 255 };
	}

	// maskOrigin is the mask pixel corresponding to destination (0, 0).
	// Only mask alpha is coverage; apply once per shape, or once per ordered member.
	inline void CompositeMask(Image& destination, const Image& mask, const Color ink,
		const bool paint, const Point maskOrigin = { 0, 0 }, const IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No)
	{
		REQUIRE((0 <= maskOrigin.x && 0 <= maskOrigin.y
			&& maskOrigin.x <= mask.width() && maskOrigin.y <= mask.height()
			&& destination.width() <= mask.width() - maskOrigin.x
			&& destination.height() <= mask.height() - maskOrigin.y));
		for (int32 y = 0; y < destination.height(); ++y)
			for (int32 x = 0; x < destination.width(); ++x)
				destination[y][x] = Composite(ink, destination[y][x], mask[y + maskOrigin.y][x + maskOrigin.x].a, paint, premultiplied);
	}

	// Geometry and boundary inclusion belong to the caller's independent predicate.
	template <class Contains>
	uint8 SampleCoverage(const Point pixel, const bool aa, const Contains& contains)
	{
		const int32 samples = aa ? 4 : 1;
		int32 covered = 0;
		for (int32 sy = 0; sy < samples; ++sy)
			for (int32 sx = 0; sx < samples; ++sx)
				covered += contains(Vec2{ pixel.x + (sx + 0.5) / samples, pixel.y + (sy + 0.5) / samples });
		return static_cast<uint8>((covered * 255 + samples * samples / 2) / (samples * samples));
	}

	template <class Contains>
	Image SampleMask(const Size size, const bool aa, const Contains& contains)
	{
		Image image{ size, Color{ 0, 0 } };
		for (int32 y = 0; y < size.y; ++y)
			for (int32 x = 0; x < size.x; ++x)
			{
				const uint8 coverage = SampleCoverage({ x, y }, aa, contains);
				image[y][x] = Color{ coverage, coverage };
			}
		return image;
	}

	// Use with CHECK_THAT / REQUIRE_THAT to retain the caller's assertion location.
	// The expected image must outlive the matcher. RGBA is byte-exact by default;
	// an explicit RGB tolerance leaves alpha exact and bounds every color channel.
	// A total limit can additionally restrict the sum of absolute differences across the image.
	class ImageEquals : public Catch::Matchers::MatcherBase<Image>
	{
	public:

		explicit ImageEquals(const Image& expected, const uint8 maxRGBDifference = 0,
			const uint64 maxTotalDifference = std::numeric_limits<uint64>::max())
			: m_expected{ expected }, m_maxRGBDifference{ maxRGBDifference }, m_maxTotalDifference{ maxTotalDifference } {}

		bool match(const Image& actual) const override
		{
			m_difference.clear();
			if (actual == m_expected) return true;
			std::ostringstream message;
			bool withinTolerance = false;
			if (actual.size() != m_expected.size())
			{
				message << "actual size " << actual.width() << 'x' << actual.height();
			}
			else
			{
				size_t differingPixels = 0;
				std::array<int32, 4> maximumDifference{};
				uint64 totalDifference = 0;
				Point minimumPosition = actual.size(), maximumPosition{ -1, -1 };
				for (int32 y = 0; y < actual.height(); ++y)
					for (int32 x = 0; x < actual.width(); ++x)
						if (actual[y][x] != m_expected[y][x])
						{
							const Color a = actual[y][x], b = m_expected[y][x];
							if (differingPixels == 0)
							{
								const auto rgba = [&](Color c)
								{
									message << '(' << uint32(c.r) << ", " << uint32(c.g) << ", " << uint32(c.b) << ", " << uint32(c.a) << ')';
								};
								message << "first difference at (" << x << ", " << y << "): actual RGBA ";
								rgba(a);
								message << ", expected RGBA ";
								rgba(b);
							}
							++differingPixels;
							minimumPosition = { Min(minimumPosition.x, x), Min(minimumPosition.y, y) };
							maximumPosition = { Max(maximumPosition.x, x), Max(maximumPosition.y, y) };
							const std::array differences{ Abs(int32(a.r) - b.r), Abs(int32(a.g) - b.g),
								Abs(int32(a.b) - b.b), Abs(int32(a.a) - b.a) };
							for (size_t channel = 0; channel < differences.size(); ++channel)
							{
								maximumDifference[channel] = Max(maximumDifference[channel], differences[channel]);
								totalDifference += differences[channel];
							}
						}
				message << "; differing pixels " << differingPixels << '/' << actual.pixelCount()
					<< "; maximum RGBA difference (" << maximumDifference[0] << ", " << maximumDifference[1]
					<< ", " << maximumDifference[2] << ", " << maximumDifference[3] << ')'
					<< "; total channel difference " << totalDifference
					<< "; bounds (" << minimumPosition.x << ", " << minimumPosition.y << ")-("
					<< maximumPosition.x << ", " << maximumPosition.y << ')';
				withinTolerance = ((maximumDifference[0] <= m_maxRGBDifference)
					&& (maximumDifference[1] <= m_maxRGBDifference)
					&& (maximumDifference[2] <= m_maxRGBDifference) && (maximumDifference[3] == 0)
					&& (totalDifference <= m_maxTotalDifference));
			}
			m_difference = message.str();
			return withinTolerance;
		}

		std::string describe() const override
		{
			std::ostringstream message;
			message << "equals expected image " << m_expected.width() << 'x' << m_expected.height();
			if (m_maxRGBDifference != 0)
				message << "; RGB tolerance " << uint32(m_maxRGBDifference) << " with exact alpha";
			if (m_maxTotalDifference != std::numeric_limits<uint64>::max())
				message << "; total difference limit " << m_maxTotalDifference;
			if (!m_difference.empty()) message << "; " << m_difference;
			return message.str();
		}

	private:

		const Image& m_expected;
		uint8 m_maxRGBDifference;
		uint64 m_maxTotalDifference;
		mutable std::string m_difference;
	};
}
