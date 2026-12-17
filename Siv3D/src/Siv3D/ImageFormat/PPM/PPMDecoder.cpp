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
// Original author: Kenta Masuda (OpenSiv3D 実装会, v0.6)
//-----------------------------------------------

# include <Siv3D/ImageFormat/PPMDecoder.hpp>
# include <Siv3D/PPMType.hpp>
# include "PPMHeader.hpp"
# include <algorithm>
# include <array>
# include <cstring>
# include <type_traits>

namespace s3d
{
	namespace
	{
		constexpr uint32 InvalidSample = 0xFFFFFFFFu;

		struct Header
		{
			PPMType type;
			Size size;
			uint32 maxValue;

			[[nodiscard]]
			ImagePixelFormat pixelFormat() const noexcept
			{
				if ((type == PPMType::P3) || (type == PPMType::P6))
				{
					return ImagePixelFormat::R8G8B8;
				}

				return ((maxValue < 256) ? ImagePixelFormat::Gray8 : ImagePixelFormat::Gray16);
			}

			[[nodiscard]]
			int64 minRasterBytes() const noexcept
			{
				const int64 pixels = (static_cast<int64>(size.x) * size.y);
				const int64 sampleBytes = ((maxValue < 256) ? 1 : 2);

				// P1 は区切りを省略でき、P2・P3 は最終サンプル直後の EOF を許す。
				switch (type)
				{
				case PPMType::P1: return pixels;
				case PPMType::P2: return (pixels * 2 - 1);
				case PPMType::P3: return (pixels * 6 - 1);
				case PPMType::P4: return ((static_cast<int64>(size.x) + 7) / 8 * size.y);
				case PPMType::P5: return (pixels * sampleBytes);
				case PPMType::P6: return (pixels * 3 * sampleBytes);
				default: return 0;
				}
			}
		};

		// 情報取得時は lookahead、復号時は read で同じヘッダを解析する。
		template <class Reader>
		class PPMInput
		{
		public:

			explicit PPMInput(Reader& reader)
				: m_reader{ reader }
				, m_pos{ reader.getPos() }
				, m_size{ reader.size() } {}

			[[nodiscard]]
			int64 remaining() const noexcept
			{
				return ((m_size - m_pos) + (m_end - m_current));
			}

			[[nodiscard]]
			Optional<Header> readHeader()
			{
				if ((not ensure(3)) || (not detail::IsPPMHeader({ m_current, 3 })))
				{
					return none;
				}

				const auto type = static_cast<PPMType>(m_current[1] - '1');
				m_current += 2;

				const uint32 width = readNumber(Image::MaxWidth);
				const uint32 height = readNumber(Image::MaxHeight);
				if ((width == 0) || (width == InvalidSample) || (height == 0) || (height == InvalidSample))
				{
					return none;
				}

				const uint32 maxValue = (((type == PPMType::P1) || (type == PPMType::P4)) ? 1u : readNumber(65535));
				if ((maxValue == 0) || (maxValue == InvalidSample))
				{
					return none;
				}

				return Header{ type, Size{ static_cast<int32>(width), static_cast<int32>(height) }, maxValue };
			}

			[[nodiscard]]
			uint32 readNumber(const uint32 limit, const bool allowEOF = false)
			{
				if (not skipSeparators())
				{
					return InvalidSample;
				}

				uint32 value = 0;
				do
				{
					const uint32 digit = static_cast<uint32>(*m_current - '0');
					if (9 < digit)
					{
						return InvalidSample;
					}

					// limit は最大 65535。各桁で範囲を検査すれば、次の 10 倍も uint32 に収まる。
					value = (value * 10 + digit);
					if (limit < value)
					{
						return InvalidSample;
					}

					++m_current;
					if (not ensure(1))
					{
						return ((allowEOF && (m_pos == m_size)) ? value : InvalidSample);
					}
				} while (('0' <= *m_current) && (*m_current <= '9'));

				// P4～P6 はここで画素が始まる。空白は 1 文字だけ消費する。
				return (readSeparator(allowEOF) ? value : InvalidSample);
			}

			[[nodiscard]]
			uint32 readTextByte()
			{
				// 通常の P2・P3 は 1～3 桁と空白 1 文字。桁数ごとのループを省く。
				if (4 <= (m_end - m_current))
				{
					const uint32 a = static_cast<uint32>(m_current[0] - '0');
					const uint32 b = static_cast<uint32>(m_current[1] - '0');
					const uint32 c = static_cast<uint32>(m_current[2] - '0');
					const uint32 digits = ((9 < b) ? 1u : ((9 < c) ? 2u : 3u));

					if ((a <= 9) && detail::IsPPMWhitespace(m_current[digits]))
					{
						m_current += (digits + 1);
						const uint32 prefix = ((b <= 9) ? (a * 10 + b) : a);
						return ((digits == 3) ? (prefix * 10 + c) : prefix);
					}
				}

				return readNumber(255, true);
			}

			[[nodiscard]]
			bool readBitmap(Image& image, const bool binary)
			{
				if (not binary)
				{
					for (Color& pixel : image)
					{
						// 既定の P1 出力では、行の途中は空白と数字のペアが続く。
						if ((2 <= (m_end - m_current)) && (m_current[0] == ' ')
							&& (static_cast<uint32>(m_current[1] - '0') <= 1))
						{
							pixel = Color{ (m_current[1] == '1') ? 0 : 255 };
							m_current += 2;
							continue;
						}

						if ((not skipSeparators()) || ((*m_current != '0') && (*m_current != '1')))
						{
							return false;
						}

						pixel = Color{ ((*m_current++ == '1') ? 0 : 255) };
					}

					return (ensure(1) ? readSeparator(true) : (m_pos == m_size));
				}

				Color* dst = image.data();
				for (int32 y = 0; y < image.height(); ++y)
				{
					for (int32 x = 0; x < image.width(); x += 8)
					{
						if (not ensure(1))
						{
							return false;
						}

						const uint8 bits = *m_current++;
						const int32 count = std::min(8, (image.width() - x));
						for (int32 i = 0; i < count; ++i)
						{
							*dst++ = Color{ ((bits & (0x80u >> i)) ? 0 : 255) };
						}
					}
				}

				return true;
			}

			[[nodiscard]]
			std::span<const uint8> readBlock(const size_t pixels, const size_t pixelBytes)
			{
				if (not ensure(pixelBytes))
				{
					return{};
				}

				const size_t count = std::min(pixels, (static_cast<size_t>(m_end - m_current) / pixelBytes));
				const std::span<const uint8> block{ m_current, (count * pixelBytes) };
				m_current += block.size();
				return block;
			}

		private:

			[[nodiscard]]
			bool ensure(const size_t required)
			{
				return ((required <= static_cast<size_t>(m_end - m_current)) || refill(required));
			}

			[[nodiscard]]
			bool refill(const size_t required)
			{
				// 分割された画素の先頭部分を次のブロックに持ち越す。
				const size_t carry = static_cast<size_t>(m_end - m_current);
				if (carry)
				{
					std::memmove(m_buffer.data(), m_current, carry);
				}

				m_current = m_buffer.data();
				m_end = (m_current + carry);

				do
				{
					if ((m_pos < 0) || (m_size <= m_pos))
					{
						return false;
					}

					const int64 request = std::min<int64>((m_size - m_pos), (m_buffer.data() + m_buffer.size() - m_end));
					int64 count;
					if constexpr (std::is_const_v<Reader>)
					{
						count = m_reader.lookahead(m_end, m_pos, request);
					}
					else
					{
						count = m_reader.read(m_end, request);
					}

					if ((count <= 0) || (request < count))
					{
						return false;
					}

					m_end += count;
					m_pos += count;
				} while (static_cast<size_t>(m_end - m_current) < required);

				return true;
			}

			[[nodiscard]]
			bool readSeparator(const bool allowEOF = false)
			{
				if (*m_current == '#')
				{
					do
					{
						++m_current;
						if (not ensure(1))
						{
							return (allowEOF && (m_pos == m_size));
						}
					} while ((*m_current != '\r') && (*m_current != '\n'));
				}
				else if (not detail::IsPPMWhitespace(*m_current))
				{
					return false;
				}

				++m_current;
				return true;
			}

			[[nodiscard]]
			bool skipSeparators()
			{
				while (ensure(1))
				{
					if ((not detail::IsPPMWhitespace(*m_current)) && (*m_current != '#'))
					{
						return true;
					}

					if (not readSeparator())
					{
						return false;
					}
				}

				return false;
			}

			Reader& m_reader;
			int64 m_pos;
			const int64 m_size;
			std::array<uint8, (std::is_const_v<Reader> ? 256 : 16384)> m_buffer;
			uint8* m_current = m_buffer.data();
			uint8* m_end = m_current;
		};

		template <bool RGB, class Pixel, class Next>
		[[nodiscard]]
		bool ReadPixels(Pixel* const dst, const size_t count, Next next)
		{
			for (size_t i = 0; i < count; ++i)
			{
				const uint32 first = next();
				if constexpr (RGB)
				{
					const uint32 g = next();
					const uint32 b = next();
					if (255 < (first | g | b))
					{
						return false;
					}

					dst[i] = Color{ first, g, b };
				}
				else
				{
					if ((std::is_same_v<Pixel, Color> ? 255u : 65535u) < first)
					{
						return false;
					}

					dst[i] = static_cast<Pixel>(first);
				}
			}

			return true;
		}

		template <bool RGB, size_t SampleBytes, class Pixel, class Convert>
		[[nodiscard]]
		bool ReadRaw(PPMInput<IReader>& input, Pixel* dst, size_t remaining, Convert convert)
		{
			constexpr size_t PixelBytes = (SampleBytes * (RGB ? 3 : 1));
			while (remaining)
			{
				const auto block = input.readBlock(remaining, PixelBytes);
				if (block.empty())
				{
					return false;
				}

				const uint8* src = block.data();
				const size_t count = (block.size() / PixelBytes);
				const auto next = [&]()
				{
					if constexpr (SampleBytes == 1)
					{
						return convert(*src++);
					}
					else
					{
						const uint32 sample = ((static_cast<uint32>(src[0]) << 8) | src[1]);
						src += 2;
						return convert(sample);
					}
				};

				if (not ReadPixels<RGB>(dst, count, next))
				{
					return false;
				}

				dst += count;
				remaining -= count;
			}

			return true;
		}

		template <bool RGB, class Pixel>
		[[nodiscard]]
		bool ReadSamples(PPMInput<IReader>& input, const Header& header, Pixel* const dst)
		{
			const size_t count = static_cast<size_t>(header.size.area());
			const uint32 maxValue = header.maxValue;
			const bool text = ((header.type == PPMType::P2) || (header.type == PPMType::P3));
			constexpr uint32 OutputMax = (std::is_same_v<Pixel, Color> ? 255u : 65535u);

			if (maxValue == OutputMax)
			{
				if (text)
				{
					if constexpr (OutputMax == 255)
					{
						return ReadPixels<RGB>(dst, count, [&]() { return input.readTextByte(); });
					}

					return ReadPixels<RGB>(dst, count, [&]() { return input.readNumber(65535, true); });
				}

				return ReadRaw<RGB, ((OutputMax == 255) ? 1 : 2)>(input, dst, count, [](uint32 v) { return v; });
			}

			const auto normalize = [maxValue](const uint32 value)
			{
				return ((maxValue < value) ? InvalidSample : ((value * OutputMax + maxValue / 2) / maxValue));
			};

			if (text)
			{
				if (maxValue < 256)
				{
					return ReadPixels<RGB>(dst, count, [&]() { return normalize(input.readTextByte()); });
				}

				return ReadPixels<RGB>(dst, count, [&]() { return normalize(input.readNumber(maxValue, true)); });
			}
			else if (maxValue < 256)
			{
				return ReadRaw<RGB, 1>(input, dst, count, normalize);
			}
			else
			{
				return ReadRaw<RGB, 2>(input, dst, count, normalize);
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView PPMDecoder::name() const noexcept
	{
		return U"PPM"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat PPMDecoder::imageFormat() const noexcept
	{
		return ImageFormat::PPM;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isHeader
	//
	////////////////////////////////////////////////////////////////

	bool PPMDecoder::isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept
	{
		return detail::IsPPMHeader(bytes);
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> PPMDecoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 4> Extensions = { U"ppm", U"pgm", U"pbm", U"pnm" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getImageInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<ImageInfo> PPMDecoder::getImageInfo(const FilePathView path) const
	{
		return IImageDecoder::getImageInfo(path);
	}

	Optional<ImageInfo> PPMDecoder::getImageInfo(const IReader& reader, const FilePathView) const
	{
		if ((not reader) || (not reader.supportsLookahead()))
		{
			return none;
		}

		PPMInput input{ reader };
		const auto header = input.readHeader();
		if (not header)
		{
			return none;
		}

		return ImageInfo{ header->size, ImageFormat::PPM, header->pixelFormat(), false };
	}

	////////////////////////////////////////////////////////////////
	//
	//	decode
	//
	////////////////////////////////////////////////////////////////

	Image PPMDecoder::decode(const FilePathView path, const PremultiplyAlpha premultiplyAlpha) const
	{
		return IImageDecoder::decode(path, premultiplyAlpha);
	}

	Image PPMDecoder::decode(std::unique_ptr<IReader> reader, const FilePathView, const PremultiplyAlpha) const
	{
		if ((not reader) || (not *reader))
		{
			return{};
		}

		PPMInput input{ *reader };
		const auto header = input.readHeader();
		if ((not header) || (input.remaining() < header->minRasterBytes()))
		{
			return{};
		}

		Image image{ header->size };
		switch (header->type)
		{
		case PPMType::P1:
		case PPMType::P4:
			if (not input.readBitmap(image, (header->type == PPMType::P4)))
			{
				return{};
			}
			break;
		case PPMType::P2:
		case PPMType::P5:
			if (not ReadSamples<false>(input, *header, image.data()))
			{
				return{};
			}
			break;
		case PPMType::P3:
		case PPMType::P6:
			if (not ReadSamples<true>(input, *header, image.data()))
			{
				return{};
			}
			break;
		default:
			return{};
		}

		return image;
	}

	////////////////////////////////////////////////////////////////
	//
	//	decodeGray16
	//
	////////////////////////////////////////////////////////////////

	Grid<uint16> PPMDecoder::decodeGray16(const FilePathView path) const
	{
		return IImageDecoder::decodeGray16(path);
	}

	Grid<uint16> PPMDecoder::decodeGray16(std::unique_ptr<IReader> reader, const FilePathView) const
	{
		if ((not reader) || (not *reader))
		{
			return{};
		}

		PPMInput input{ *reader };
		const auto header = input.readHeader();
		if ((not header) || (header->pixelFormat() != ImagePixelFormat::Gray16)
			|| (input.remaining() < header->minRasterBytes()))
		{
			return{};
		}

		Grid<uint16> image{ header->size };
		if (not ReadSamples<false>(input, *header, image.data()))
		{
			return{};
		}

		return image;
	}
}
