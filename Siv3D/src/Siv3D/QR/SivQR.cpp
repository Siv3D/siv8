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

# include <Siv3D/QR.hpp>
# include <Siv3D/BinaryFileWriter.hpp>
# include <Siv3D/Utility.hpp>
# include <ThirdParty/qrcodegen/qrcodegen.h>
# include <ThirdParty/simdutf/simdutf.h>
# include <algorithm>
# include <charconv>
# include <cstring>

namespace s3d::QR
{
	namespace
	{
		// バージョン 40-L の数字モードとバイトモードの上限
		constexpr size_t MaxDigits = 7089;
		constexpr size_t MaxBytes = 2953;
		static_assert(MaxBytes <= qrcodegen_BUFFER_LEN_MAX);

		[[nodiscard]]
		bool ValidOptions(const EncodeOptions& options) noexcept
		{
			return ((options.errorCorrection <= QRErrorCorrection::High)
				&& (MinVersion <= options.minVersion) && (options.minVersion <= options.maxVersion)
				&& (options.maxVersion <= MaxVersion) && (-1 <= options.mask) && (options.mask <= 7));
		}

		// 符号化に失敗した場合は一辺の長さを 0 とし、出力バッファを参照しない。
		struct Symbol
		{
			uint8 data[qrcodegen_BUFFER_LEN_MAX];
			uint8 temp[qrcodegen_BUFFER_LEN_MAX];

			[[nodiscard]]
			int32 encodeBytes(const std::span<const Byte> bytes, const bool utf8, const EncodeOptions& options)
			{
				if (bytes.size() > MaxBytes)
				{
					return 0;
				}

				// セグメントの読み取りが済んでから作業領域が使われるため、同じ配列を使える。
				uint8 eci[3];
				qrcodegen_Segment segments[2];
				size_t count = 0;
				if (utf8)
				{
					segments[count++] = qrcodegen_makeEci(26, eci);
				}
				segments[count++] = qrcodegen_makeBytes(reinterpret_cast<const uint8*>(bytes.data()), bytes.size(), temp);

				const bool ok = qrcodegen_encodeSegmentsAdvanced(segments, count, static_cast<qrcodegen_Ecc>(options.errorCorrection),
					options.minVersion, options.maxVersion, static_cast<qrcodegen_Mask>(options.mask), options.boostErrorCorrection, temp, data);
				return (ok ? qrcodegen_getSize(data) : 0);
			}

			[[nodiscard]]
			int32 encodeText(const StringView text, const EncodeOptions& options)
			{
				if ((not ValidOptions(options)) || (text.size() > MaxDigits))
				{
					return 0;
				}

				char utf8[MaxDigits + 1];
				size_t length = 0;
				if (not text.isEmpty())
				{
					length = simdutf::utf8_length_from_utf32(text.data(), text.size());
					if ((length > MaxDigits) || (simdutf::convert_utf32_to_utf8(text.data(), text.size(), utf8) == 0))
					{
						return 0;
					}
				}

				// 非 ASCII には ECI を付ける。NUL も終端とせずデータとして渡す。
				const bool nonASCII = (length != text.size());
				if (nonASCII || std::memchr(utf8, 0, length))
				{
					return encodeBytes(std::as_bytes(std::span{ utf8, length }), nonASCII, options);
				}

				utf8[length] = '\0';
				const bool ok = qrcodegen_encodeText(utf8, temp, data, static_cast<qrcodegen_Ecc>(options.errorCorrection),
					options.minVersion, options.maxVersion, static_cast<qrcodegen_Mask>(options.mask), options.boostErrorCorrection);
				return (ok ? qrcodegen_getSize(data) : 0);
			}

			bool writeGrid(const int32 side, Grid<bool>& dst) const
			{
				if (dst.size() != Size{ side, side })
				{
					dst.clear();
					dst.resize(side, side);
				}

				for (int32 y = 0; y < side; ++y)
				{
					bool* const row = dst[y];
					for (int32 x = 0; x < side; ++x)
					{
						row[x] = qrcodegen_getModule(data, x, y);
					}
				}
				return (side != 0);
			}
		};

		[[nodiscard]]
		int32 OutputSize(const int32 side, const int32 cellSize, const int32 borderCells) noexcept
		{
			if ((side <= 0) || (side > (17 + 4 * MaxVersion)) || (cellSize <= 0) || (borderCells < 0))
			{
				return 0;
			}

			const int64 cells = (side + 2LL * borderCells);
			if (cells > (Min(Image::MaxWidth, Image::MaxHeight) / cellSize))
			{
				return 0;
			}
			return (static_cast<int32>(cells) * cellSize);
		}

		bool WriteImage(Image& dst, const int32 side, const int32 cellSize, const int32 borderCells, const auto& isDark)
		{
			const int32 size = OutputSize(side, cellSize, borderCells);
			if (size == 0)
			{
				dst.clear();
				return false;
			}

			if (dst.size() != Size{ size, size })
			{
				dst.clear();
				dst.resize(size, size);
			}

			const int32 margin = (borderCells * cellSize);
			Color* row = std::fill_n(dst.data(), (margin * size), Color{ 255 });
			for (int32 y = 0; y < side; ++y)
			{
				// 各セル行の先頭の 1 走査線だけ展開し、同じ行の残りに複製する。
				Color* pixels = std::fill_n(row, margin, Color{ 255 });
				for (int32 x = 0; x < side; ++x)
				{
					pixels = std::fill_n(pixels, cellSize, (isDark(x, y) ? Color{ 0 } : Color{ 255 }));
				}
				std::fill_n(pixels, margin, Color{ 255 });
				for (int32 i = 1; i < cellSize; ++i)
				{
					std::copy_n(row, size, (row + i * size));
				}
				row += (size * cellSize);
			}
			std::fill_n(row, (margin * size), Color{ 255 });
			return true;
		}

		[[nodiscard]]
		std::string SVGSource(const Grid<bool>& qr, const int32 borderCells)
		{
			const int32 size = OutputSize(qr.width(), 1, borderCells);
			if ((size == 0) || (qr.width() != qr.height()))
			{
				return{};
			}

			std::string result;
			result.reserve(160 + qr.elementCount() * 4);
			const auto append = [&](const int32 value)
			{
				char digits[12];
				result.append(digits, std::to_chars(digits, std::end(digits), value).ptr);
			};

			result += R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 )";
			append(size);
			result += ' ';
			append(size);
			result += R"(" shape-rendering="crispEdges"><rect width="100%" height="100%" fill="white"/><path d=")";
			for (int32 y = 0; y < qr.height(); ++y)
			{
				const bool* const row = qr[y];
				for (int32 x = 0; x < qr.width();)
				{
					if (not row[x])
					{
						++x;
						continue;
					}

					// 水平方向に連続する黒いセルを 1 つの矩形にまとめる。
					const int32 start = x;
					do
					{
						++x;
					} while ((x < qr.width()) && row[x]);

					result += 'M';
					append(start + borderCells);
					result += ' ';
					append(y + borderCells);
					result += 'h';
					append(x - start);
					result += "v1H";
					append(start + borderCells);
					result += 'z';
				}
			}
			result += R"("/></svg>)";
			return result;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	EncodeText, EncodeBinary
	//
	////////////////////////////////////////////////////////////////

	Grid<bool> EncodeText(const StringView text, const EncodeOptions& options)
	{
		Grid<bool> result;
		EncodeText(text, result, options);
		return result;
	}

	bool EncodeText(const StringView text, Grid<bool>& dst, const EncodeOptions& options)
	{
		Symbol symbol;
		const int32 side = symbol.encodeText(text, options);
		return symbol.writeGrid(side, dst);
	}

	Grid<bool> EncodeBinary(const std::span<const Byte> data, const EncodeOptions& options)
	{
		Grid<bool> result;
		EncodeBinary(data, result, options);
		return result;
	}

	bool EncodeBinary(const std::span<const Byte> data, Grid<bool>& dst, const EncodeOptions& options)
	{
		Symbol symbol;
		const int32 side = (ValidOptions(options) ? symbol.encodeBytes(data, false, options) : 0);
		return symbol.writeGrid(side, dst);
	}

	////////////////////////////////////////////////////////////////
	//
	//	MakeImage
	//
	////////////////////////////////////////////////////////////////

	Image MakeImage(const Grid<bool>& qr, const int32 cellSize, const int32 borderCells)
	{
		Image result;
		MakeImage(qr, result, cellSize, borderCells);
		return result;
	}

	bool MakeImage(const Grid<bool>& qr, Image& dst, const int32 cellSize, const int32 borderCells)
	{
		const int32 side = ((qr.width() == qr.height()) ? qr.width() : 0);
		return WriteImage(dst, side, cellSize, borderCells, [&](int32 x, int32 y) { return qr[y][x]; });
	}

	Image MakeImage(const StringView text, const int32 cellSize, const int32 borderCells, const EncodeOptions& options)
	{
		Image result;
		MakeImage(text, result, cellSize, borderCells, options);
		return result;
	}

	bool MakeImage(const StringView text, Image& dst, const int32 cellSize, const int32 borderCells, const EncodeOptions& options)
	{
		Symbol symbol;
		const int32 side = symbol.encodeText(text, options);
		return WriteImage(dst, side, cellSize, borderCells, [&](int32 x, int32 y) { return qrcodegen_getModule(symbol.data, x, y); });
	}

	////////////////////////////////////////////////////////////////
	//
	//	MakeSVG, SaveSVG
	//
	////////////////////////////////////////////////////////////////

	SVG MakeSVG(const Grid<bool>& qr, const int32 borderCells)
	{
		const std::string source = SVGSource(qr, borderCells);
		return (source.empty() ? SVG{} : SVG::Parse(source));
	}

	bool SaveSVG(const FilePathView path, const Grid<bool>& qr, const int32 borderCells)
	{
		const std::string source = SVGSource(qr, borderCells);
		if (source.empty())
		{
			return false;
		}

		BinaryFileWriter writer{ path };
		if (not writer)
		{
			return false;
		}

		const int64 size = static_cast<int64>(source.size());
		const bool written = (writer.write(source.data(), size) == size);
		const bool closed = writer.close();
		return (written && closed);
	}
}
