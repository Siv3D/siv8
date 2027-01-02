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

# include <Siv3D/ImageFormat/PPMEncoder.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Blob.hpp>
# include <Siv3D/Utility.hpp>
# include <array>
# include <charconv>
# include <cstring>
# include <iterator>
# include <type_traits>

namespace s3d
{
	namespace
	{
		struct DecimalSample
		{
			char chars[4];
			uint32 length;
		};

		// 十進表記と後続の空白をまとめて引けるようにする。
		constexpr auto DecimalSamples = []
		{
			std::array<DecimalSample, 256> table{};

			for (uint32 i = 0; i < table.size(); ++i)
			{
				auto& sample = table[i];
				if (100 <= i)
				{
					sample.chars[sample.length++] = static_cast<char>('0' + (i / 100));
				}
				if (10 <= i)
				{
					sample.chars[sample.length++] = static_cast<char>('0' + (i / 10 % 10));
				}
				sample.chars[sample.length++] = static_cast<char>('0' + (i % 10));
				sample.chars[sample.length++] = ' ';
			}

			return table;
		}();

		inline void AppendSample(char*& dst, const uint8 value) noexcept
		{
			// 各サンプルに最大 4 バイト確保済み。余った部分は次のサンプルで上書きする。
			const auto& sample = DecimalSamples[value];
			std::memcpy(dst, sample.chars, sizeof(sample.chars));
			dst += sample.length;
		}

		[[nodiscard]]
		static bool Write(IWriter& writer, const void* data, const int64 bytes)
		{
			return (writer.write(data, bytes) == bytes);
		}

		[[nodiscard]]
		static bool Write(Blob& blob, const void* data, const int64 bytes)
		{
			// 出力の上限を予約済み。独立した作業バッファからブロック単位でコピーする。
			const size_t pos = blob.size();
			blob.resize(pos + static_cast<size_t>(bytes));
			std::memcpy((blob.data() + pos), data, static_cast<size_t>(bytes));
			return true;
		}

		template <PPMType Format>
		[[nodiscard]]
		static bool WritePlain(const ImageView image, auto& writer)
		{
			// 数値の桁数にかかわらず、画素の境界で 70 文字以内に折り返す。
			constexpr int32 MaxBytesPerPixel = ((Format == PPMType::P3) ? 12 : (Format == PPMType::P2) ? 4 : 2);
			constexpr int32 PixelsPerLine = (70 / MaxBytesPerPixel);
			char buffer[32 * 1024];
			char* dst = buffer;

			for (int32 y = 0; y < image.height(); ++y)
			{
				const Color* src = image[y];
				for (int32 x = 0; x < image.width(); x += PixelsPerLine)
				{
					if ((std::end(buffer) - dst) < 70)
					{
						const int64 bytes = (dst - buffer);
						if (not Write(writer, buffer, bytes))
						{
							return false;
						}
						dst = buffer;
					}

					const int32 count = Min(PixelsPerLine, (image.width() - x));
					for (int32 i = 0; i < count; ++i, ++src)
					{
						if constexpr (Format == PPMType::P3)
						{
							AppendSample(dst, src->r);
							AppendSample(dst, src->g);
							AppendSample(dst, src->b);
						}
						else if constexpr (Format == PPMType::P2)
						{
							AppendSample(dst, src->grayscale8());
						}
						else
						{
							*dst++ = ((src->grayscale8() < 128) ? '1' : '0');
							*dst++ = ' ';
						}
					}

					dst[-1] = '\n';
				}
			}

			const int64 bytes = (dst - buffer);
			return Write(writer, buffer, bytes);
		}

		[[nodiscard]]
		static bool WriteBitmap(const ImageView image, auto& writer)
		{
			const int32 width = image.width();
			const int32 rowBytes = ((width + 7) / 8);
			uint8 row[(Image::MaxWidth + 7) / 8];

			for (int32 y = 0; y < image.height(); ++y)
			{
				const Color* src = image[y];
				for (int32 x = 0; x < width; x += 8)
				{
					uint8 bits = 0;
					const int32 count = Min(8, (width - x));
					for (int32 i = 0; i < count; ++i, ++src)
					{
						bits |= static_cast<uint8>((src->grayscale8() < 128) << (7 - i));
					}
					row[x / 8] = bits;
				}

				if (not Write(writer, row, rowBytes))
				{
					return false;
				}
			}

			return true;
		}

		template <size_t BytesPerPixel>
		[[nodiscard]]
		static bool WriteBinary(const auto* src, size_t remaining, auto& writer)
		{
			constexpr size_t BlockPixels = 8192;
			uint8 buffer[BlockPixels * BytesPerPixel];

			while (remaining)
			{
				const size_t count = Min(remaining, BlockPixels);
				for (size_t i = 0; i < count; ++i)
				{
					if constexpr (BytesPerPixel == 3)
					{
						buffer[i * 3] = src[i].r;
						buffer[i * 3 + 1] = src[i].g;
						buffer[i * 3 + 2] = src[i].b;
					}
					else if constexpr (BytesPerPixel == 2)
					{
						buffer[i * 2] = static_cast<uint8>(src[i] >> 8);
						buffer[i * 2 + 1] = static_cast<uint8>(src[i]);
					}
					else
					{
						buffer[i] = src[i].grayscale8();
					}
				}

				const int64 bytes = static_cast<int64>(count * BytesPerPixel);
				if (not Write(writer, buffer, bytes))
				{
					return false;
				}

				src += count;
				remaining -= count;
			}

			return true;
		}

		template <size_t BytesPerPixel>
		[[nodiscard]]
		static bool WriteBinary(const ImageView image, auto& writer)
		{
			if (image.bytesPerRow() == (image.width() * sizeof(Color)))
			{
				return WriteBinary<BytesPerPixel>(image.data(), image.pixelCount(), writer);
			}

			for (int32 y = 0; y < image.height(); ++y)
			{
				if (not WriteBinary<BytesPerPixel>(image[y], image.width(), writer))
				{
					return false;
				}
			}
			return true;
		}

		[[nodiscard]]
		static bool IsValidInput(const auto& image, const PPMType format) noexcept
		{
			return ((0 < image.width()) && (image.width() <= Image::MaxWidth)
				&& (0 < image.height()) && (image.height() <= Image::MaxHeight)
				&& (format <= PPMType::P6));
		}

		[[nodiscard]]
		static size_t MaxRasterBytes(const ImageView image, const PPMType format) noexcept
		{
			switch (format)
			{
			case PPMType::P1: return (image.pixelCount() * 2);
			case PPMType::P2: return (image.pixelCount() * 4);
			case PPMType::P3: return (image.pixelCount() * 12);
			case PPMType::P4: return (static_cast<size_t>((image.width() + 7) / 8) * image.height());
			case PPMType::P5: return image.pixelCount();
			case PPMType::P6: return (image.pixelCount() * 3);
			default: return 0;
			}
		}

		[[nodiscard]]
		static size_t MaxRasterBytes(const Grid<uint16>& image, PPMType) noexcept
		{
			return image.size_bytes();
		}

		template <class Source, class Writer>
		[[nodiscard]]
		static bool EncodePPM(const Source& image, Writer& writer, const PPMType format)
		{
			if (not IsValidInput(image, format))
			{
				return false;
			}

			constexpr bool Gray16 = std::is_same_v<Source, Grid<uint16>>;
			char header[32] = { 'P', static_cast<char>('1' + static_cast<uint8>(format)), '\n' };
			char* dst = std::to_chars((header + 3), std::end(header), image.width()).ptr;
			*dst++ = ' ';
			dst = std::to_chars(dst, std::end(header), image.height()).ptr;
			*dst++ = '\n';
			if ((format != PPMType::P1) && (format != PPMType::P4))
			{
				dst = std::to_chars(dst, std::end(header), (Gray16 ? 65535 : 255)).ptr;
				*dst++ = '\n';
			}

			const int64 bytes = (dst - header);
			if constexpr (std::is_same_v<Writer, Blob>)
			{
				writer.reserve(static_cast<size_t>(bytes) + MaxRasterBytes(image, format));
			}
			else if (not writer.isOpen())
			{
				return false;
			}

			if (not Write(writer, header, bytes))
			{
				return false;
			}

			if constexpr (Gray16)
			{
				return WriteBinary<2>(image.data(), image.elementCount(), writer);
			}
			else
			{
				switch (format)
				{
				case PPMType::P1: return WritePlain<PPMType::P1>(image, writer);
				case PPMType::P2: return WritePlain<PPMType::P2>(image, writer);
				case PPMType::P3: return WritePlain<PPMType::P3>(image, writer);
				case PPMType::P4: return WriteBitmap(image, writer);
				case PPMType::P5: return WriteBinary<1>(image, writer);
				case PPMType::P6: return WriteBinary<3>(image, writer);
				default: return false;
				}
			}
		}

		[[nodiscard]]
		static Blob EncodePPM(const auto& image, const PPMType format)
		{
			Blob blob;
			if (not EncodePPM(image, blob, format))
			{
				return{};
			}
			return blob;
		}

		[[nodiscard]]
		static bool SavePPM(const auto& image, const FilePathView path, const PPMType format)
		{
			if (not IsValidInput(image, format))
			{
				return false;
			}

			BinaryFileWriter writer{ path };
			const bool encoded = EncodePPM(image, static_cast<IWriter&>(writer), format);
			const bool closed = writer.close();
			return (encoded && closed);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	name
	//
	////////////////////////////////////////////////////////////////

	StringView PPMEncoder::name() const noexcept
	{
		return U"PPM"_sv;
	}

	////////////////////////////////////////////////////////////////
	//
	//	imageFormat
	//
	////////////////////////////////////////////////////////////////

	ImageFormat PPMEncoder::imageFormat() const noexcept
	{
		return ImageFormat::PPM;
	}

	////////////////////////////////////////////////////////////////
	//
	//	possibleExtensions
	//
	////////////////////////////////////////////////////////////////

	std::span<const StringView> PPMEncoder::possibleExtensions() const noexcept
	{
		static constexpr std::array<StringView, 4> Extensions = { U"ppm", U"pgm", U"pbm", U"pnm" };
		return Extensions;
	}

	////////////////////////////////////////////////////////////////
	//
	//	save
	//
	////////////////////////////////////////////////////////////////

	bool PPMEncoder::save(const ImageView image, const FilePathView path, const IsAlphaPremultiplied) const
	{
		const String extension = FileSystem::Extension(path);
		const PPMType format = ((extension == U"pbm") ? PPMType::P1 : (extension == U"pgm") ? PPMType::P2 : DefaultFormat);
		return save(image, path, format);
	}

	bool PPMEncoder::save(const ImageView image, const FilePathView path, const PPMType format) const
	{
		return SavePPM(image, path, format);
	}

	bool PPMEncoder::save(const Grid<uint16>& image, const FilePathView path) const
	{
		return SavePPM(image, path, PPMType::P5);
	}

	////////////////////////////////////////////////////////////////
	//
	//	encode
	//
	////////////////////////////////////////////////////////////////

	bool PPMEncoder::encode(const ImageView image, IWriter& writer, const IsAlphaPremultiplied) const
	{
		return encode(image, writer, DefaultFormat);
	}

	bool PPMEncoder::encode(const ImageView image, IWriter& writer, const PPMType format) const
	{
		return EncodePPM(image, writer, format);
	}

	bool PPMEncoder::encode(const Grid<uint16>& image, IWriter& writer) const
	{
		return EncodePPM(image, writer, PPMType::P5);
	}

	Blob PPMEncoder::encode(const ImageView image, const IsAlphaPremultiplied) const
	{
		return encode(image, DefaultFormat);
	}

	Blob PPMEncoder::encode(const ImageView image, const PPMType format) const
	{
		return EncodePPM(image, format);
	}

	Blob PPMEncoder::encode(const Grid<uint16>& image) const
	{
		return EncodePPM(image, PPMType::P5);
	}
}
