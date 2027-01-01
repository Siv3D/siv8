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

# include <algorithm>
# include <array>
# include <Siv3D/ImageMask.hpp>
# include <Siv3D/ImagePixel.hpp>
# include <Siv3D/Error.hpp>
# include "ImageProcessingCommon.hpp"
# include "../Image/ImageAlpha.hpp"
# include "../Image/ImageRegion.hpp"

namespace s3d
{
	ColorGradient::ColorGradient(const std::initializer_list<Stop> stops)
		: ColorGradient(Array<Stop>(stops)) {}

	ColorGradient::ColorGradient(Array<Stop> stops)
		: m_stops{ std::move(stops) }
	{
		if (m_stops.empty())
		{
			throw Error{ "ColorGradient requires at least one stop." };
		}
		double previous = -1.0;
		for (const auto& stop : m_stops)
		{
			if (not ((0.0 <= stop.position) && (stop.position <= 1.0) && (previous < stop.position)))
			{
				throw Error{ "ColorGradient positions must be strictly increasing in [0, 1]." };
			}
			previous = stop.position;
		}
	}

	ColorF ColorGradient::operator ()(const double position) const noexcept
	{
		if (not (m_stops.front().position < position))
		{
			return m_stops.front().color;
		}
		if (m_stops.back().position <= position)
		{
			return m_stops.back().color;
		}

		const auto right = std::ranges::upper_bound((m_stops.begin() + 1), (m_stops.end() - 1),
			position, {}, &Stop::position);
		const auto& left = *(right - 1);
		const double t = ((position - left.position) / (right->position - left.position));
		return left.color.lerp(right->color, t);
	}
}

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageProcessing::Overlaps;
		using detail::ImageProcessing::Transform;
		using detail::ImageProcessing::ReadChannel;

		// Match the positions in an extracted Grid<float>, including at sharp stops.
		[[nodiscard]]
		constexpr float ChannelPosition(const uint8 value) noexcept
		{
			return (value * (1.0f / 255));
		}

		[[nodiscard]]
		Color ScaleAlpha(const Color c, const uint8 a, const IsAlphaPremultiplied premultiplied) noexcept
		{
			const uint8 alpha = Color::Div255Round(c.a * a);
			if (not premultiplied)
			{
				return c.withA(alpha);
			}
			return Color{ Color::Div255Round(c.r * a), Color::Div255Round(c.g * a), Color::Div255Round(c.b * a), alpha };
		}

		[[nodiscard]]
		Color SetAlpha(const Color c, const uint8 a, const IsAlphaPremultiplied premultiplied) noexcept
		{
			if (not premultiplied)
			{
				return c.withA(a);
			}

			// Round once, without an intermediate 8-bit straight color.
			// The numerator is below 2^16, so the Q24 error is less than
			// 1/256 and cannot reach the next integer (distance >= 1/c.a).
			static constexpr auto table = detail::ImageAlpha::MakeReciprocalTable(1u << 24);
			const uint64 invQ24 = table[c.a];
			const auto scale = [=](const uint8 v) { return (((v * a + c.a / 2) * invQ24) >> 24); };
			return Color{ scale(c.r), scale(c.g), scale(c.b), a };
		}

		void ApplyMaskRows(const ImageView src, const MutableImageView dst, const ImageView mask,
			const bool reverse, auto operation)
		{
			for (int32 i = 0; i < src.height(); ++i)
			{
				const int32 y = (reverse ? (src.height() - 1 - i) : i);
				const Color* in = src[y];
				const Color* weights = mask[y];
				Color* out = dst[y];
				const auto apply = [&](const int32 x)
				{
					out[x] = operation(in[x], weights[x]);
				};
				if (reverse)
				{
					for (int32 x = src.width(); x-- > 0;)
					{
						apply(x);
					}
				}
				else
				{
					for (int32 x = 0; x < src.width(); ++x)
					{
						apply(x);
					}
				}
			}
		}

		template <auto Operation>
		bool ApplyMask(const ImageView src, const MutableImageView dst, ImageView mask,
			const ImageChannel channel, const IsAlphaPremultiplied premultiplied)
		{
			if (not src || (src.size() != dst.size()) || (src.size() != mask.size()))
			{
				return false;
			}

			// Traverse away from unread pixels. Only opposing shifts need a snapshot.
			const auto less = std::less<const Color*>{};
			const bool shiftedSource = ((src.data() != dst.data()) && Overlaps(src, dst));
			const bool shiftedMask = ((mask.data() != dst.data()) && Overlaps(mask, dst));
			const bool reverseMask = (shiftedMask && less(mask.data(), dst.data()));
			const bool reverse = (shiftedSource ? less(src.data(), dst.data()) : reverseMask);
			Image savedMask;
			if (shiftedMask && (reverse != reverseMask))
			{
				mask.copyTo(savedMask);
				mask = savedMask;
			}

			if ((channel == ImageChannel::Alpha) && premultiplied)
			{
				ApplyMaskRows(src, dst, mask, reverse, [](const Color c, const Color weight)
				{
					return Operation(c, weight.a, IsAlphaPremultiplied::Yes);
				});
			}
			else
			{
				ApplyMaskRows(src, dst, mask, reverse, [=](const Color c, const Color weight)
				{
					return Operation(c, ReadChannel(weight, channel), premultiplied);
				});
			}
			return true;
		}

		[[nodiscard]]
		Color GradientColor(const ColorGradient& gradient, const double position, const PremultiplyAlpha output) noexcept
		{
			const ColorF c = gradient(position);
			return (output ? c.premultiplied() : c).toColor();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	WhiteMask, ExtractChannel
	//
	////////////////////////////////////////////////////////////////

	bool WhiteMask(const ImageView src, const MutableImageView dst, const ImageChannel channel)
	{
		return Transform(src, dst, [channel](const Color c)
		{
			const uint8 a = ReadChannel(c, channel);
			return Color{ a, a };
		});
	}

	Image WhiteMask(const ImageView src, const ImageChannel channel)
	{
		Image result{ src.size() };
		WhiteMask(src, result, channel);
		return result;
	}

	void ExtractChannel(const ImageView src, Grid<float>& dst, const ImageChannel channel)
	{
		if (dst.size() != src.size())
		{
			dst.clear();
			dst.resize(src.size());
		}
		for (int32 y = 0; y < src.height(); ++y)
		{
			const Color* in = src[y];
			float* out = dst[y];
			for (int32 x = 0; x < src.width(); ++x)
			{
				out[x] = ChannelPosition(ReadChannel(in[x], channel));
			}
		}
	}

	Grid<float> ExtractChannel(const ImageView src, const ImageChannel channel)
	{
		Grid<float> result;
		ExtractChannel(src, result, channel);
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	MultiplyAlpha, ReplaceAlpha, Tint
	//
	////////////////////////////////////////////////////////////////

	bool MultiplyAlpha(const ImageView src, const MutableImageView dst, const ImageView mask,
		const ImageChannel channel, const IsAlphaPremultiplied premultiplied)
	{
		return ApplyMask<ScaleAlpha>(src, dst, mask, channel, premultiplied);
	}

	Image MultiplyAlpha(const ImageView src, const ImageView mask, const ImageChannel channel, const IsAlphaPremultiplied premultiplied)
	{
		if (src.size() != mask.size())
		{
			return {};
		}
		Image result{ src.size() };
		MultiplyAlpha(src, result, mask, channel, premultiplied);
		return result;
	}

	bool ReplaceAlpha(const ImageView src, const MutableImageView dst, const ImageView mask,
		const ImageChannel channel, const IsAlphaPremultiplied premultiplied)
	{
		return ApplyMask<SetAlpha>(src, dst, mask, channel, premultiplied);
	}

	Image ReplaceAlpha(const ImageView src, const ImageView mask, const ImageChannel channel, const IsAlphaPremultiplied premultiplied)
	{
		if (src.size() != mask.size())
		{
			return {};
		}
		Image result{ src.size() };
		ReplaceAlpha(src, result, mask, channel, premultiplied);
		return result;
	}

	bool Tint(const ImageView src, const MutableImageView dst, const Color tint, const IsAlphaPremultiplied premultiplied)
	{
		if (premultiplied && (tint.a != 255))
		{
			const int32 r = (tint.r * tint.a), g = (tint.g * tint.a), b = (tint.b * tint.a);
			return Transform(src, dst, [=](const Color c)
			{
				return Color{ ((c.r * r + 32512) / 65025), ((c.g * g + 32512) / 65025),
					((c.b * b + 32512) / 65025), Color::Div255Round(c.a * tint.a) };
			});
		}
		return Transform(src, dst, [tint](const Color c)
		{
			return Color{ Color::Div255Round(c.r * tint.r), Color::Div255Round(c.g * tint.g),
				Color::Div255Round(c.b * tint.b), Color::Div255Round(c.a * tint.a) };
		});
	}

	Image Tint(const ImageView src, const Color tint, const IsAlphaPremultiplied premultiplied)
	{
		Image result{ src.size() };
		Tint(src, result, tint, premultiplied);
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Colorize
	//
	////////////////////////////////////////////////////////////////

	bool Colorize(const ImageView src, const MutableImageView dst, const ColorGradient& gradient,
		const ImageChannel channel, const PremultiplyAlpha output)
	{
		if (not src || (src.size() != dst.size()))
		{
			return false;
		}
		std::array<Color, 256> lut;
		for (size_t i = 0; i < lut.size(); ++i)
		{
			lut[i] = GradientColor(gradient, ChannelPosition(static_cast<uint8>(i)), output);
		}
		return Transform(src, dst, [&](const Color c) { return lut[ReadChannel(c, channel)]; });
	}

	Image Colorize(const ImageView src, const ColorGradient& gradient, const ImageChannel channel, const PremultiplyAlpha output)
	{
		Image result{ src.size() };
		Colorize(src, result, gradient, channel, output);
		return result;
	}

	bool Colorize(const Grid<float>& src, const MutableImageView dst, const ColorGradient& gradient, const PremultiplyAlpha output)
	{
		if (not dst || (src.size() != dst.size()))
		{
			return false;
		}
		for (int32 y = 0; y < dst.height(); ++y)
		{
			const float* in = src[y];
			Color* out = dst[y];
			for (int32 x = 0; x < dst.width(); ++x)
			{
				out[x] = GradientColor(gradient, in[x], output);
			}
		}
		return true;
	}

	Image Colorize(const Grid<float>& src, const ColorGradient& gradient, const PremultiplyAlpha output)
	{
		Image result{ src.size() };
		Colorize(src, result, gradient, output);
		return result;
	}

	////////////////////////////////////////////////////////////////
	//
	//	SourceOver, AlphaBounds, Trimmed
	//
	////////////////////////////////////////////////////////////////

	void SourceOver(const ImageView src, const MutableImageView dst, const Point pos,
		const IsAlphaPremultiplied premultiplied) noexcept
	{
		const Rect write = detail::ImageRegion::Clip(dst.size(), Rect{ pos, src.size() });
		if (write.w == 0)
		{
			return;
		}
		const ImageView input = src.subview(Rect{ (write.pos - pos), write.size });
		const MutableImageView output = dst.subview(write);
		if (premultiplied)
		{
			Transform(input, output, [](const Color s, const Color d)
			{
				const uint32 k = (255 - s.a);
				return Color{ (s.r + Color::Div255Round(d.r * k)), (s.g + Color::Div255Round(d.g * k)),
					(s.b + Color::Div255Round(d.b * k)), (s.a + Color::Div255Round(d.a * k)) };
			});
		}
		else
		{
			Transform(input, output, [](const Color s, const Color d) { return ImagePixel::SourceOverStraightDst(s, d); });
		}
	}

	Optional<Rect> AlphaBounds(const ImageView src, const uint8 threshold) noexcept
	{
		int32 left = src.width(), top = src.height(), right = -1, bottom = -1;
		for (int32 y = 0; y < src.height(); ++y)
		{
			const Color* row = src[y];
			int32 x = 0;
			while ((x < src.width()) && (row[x].a < threshold))
			{
				++x;
			}
			if (x == src.width())
			{
				continue;
			}
			left = Min(left, x);
			top = Min(top, y);
			bottom = y;
			int32 last = (src.width() - 1);
			while ((right < last) && (row[last].a < threshold))
			{
				--last;
			}
			right = Max(right, last);
		}
		if (bottom < 0)
		{
			return none;
		}
		return Rect{ left, top, (right - left + 1), (bottom - top + 1) };
	}

	Image Trimmed(const ImageView src, const uint8 threshold)
	{
		const auto bounds = AlphaBounds(src, threshold);
		return (bounds ? src.subview(*bounds).cloned() : Image{});
	}
}
