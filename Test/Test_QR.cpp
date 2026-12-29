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
# include <array>

# if SIV3D_PLATFORM(MACOS)
# include "WriterFaultInjection.hpp"
# endif

namespace
{
	// Version 1. Each reference row has its leftmost module at bit 20.
	void CheckSymbol(const Grid<bool>& grid, const std::array<uint32, 21>& rows)
	{
		REQUIRE(grid.size() == Size{ 21, 21 });
		for (size_t y = 0; y < rows.size(); ++y)
		{
			CAPTURE(y);
			uint32 row = 0;
			for (size_t x = 0; x < 21; ++x)
			{
				row = ((row << 1) | static_cast<uint32>(grid[y][x]));
			}
			CHECK(row == rows[y]);
		}
	}
}

TEST_CASE("QR.reference_symbols")
{
	// Generated independently with Core Image CIBarcodeGenerator and CIQRCodeDescriptor.
	// Numeric mode including a leading zero, data codewords 10200c566180ec11ec11ec11ec.
	CheckSymbol(QR::EncodeText(U"01234567", { .errorCorrection = QRErrorCorrection::Quartile, .mask = 7, .boostErrorCorrection = false }), {
		0x1FD57F, 0x104F41, 0x17525D, 0x175E5D, 0x17445D, 0x105E41, 0x1FD57F,
		0x001D00, 0x0AFEED, 0x0994A2, 0x1F447C, 0x093FFB, 0x054DE1, 0x0017D0,
		0x1FDD58, 0x105B4B, 0x1741CF, 0x1754E7, 0x1742E5, 0x105B2A, 0x1FCCAC,
	});

	// ECI 26 + 13 UTF-8 bytes, data codewords 71a40de697a5e69cace8aa9ef09f9880.
	Grid<bool> grid = QR::EncodeText(U"日本語😀", { .errorCorrection = QRErrorCorrection::Medium, .mask = 0 });
	CheckSymbol(grid, {
		0x1FC57F, 0x105341, 0x174A5D, 0x17425D, 0x17595D, 0x104641, 0x1FD57F,
		0x000200, 0x154812, 0x19BE64, 0x0CF022, 0x0E80F2, 0x16F841, 0x0011EE,
		0x1FCE2F, 0x1040C3, 0x175008, 0x174EFC, 0x175DF1, 0x104171, 0x1FDE2F,
	});

	// Byte mode, data codewords 4050080ff20000ec11.
	constexpr Byte bytes[]{ Byte{ 0 }, Byte{ 0x80 }, Byte{ 0xFF }, Byte{ 0x20 }, Byte{ 0 } };
	const auto* storage = grid.data();
	REQUIRE(QR::EncodeBinary(bytes, grid, { .errorCorrection = QRErrorCorrection::High, .mask = 0 }));
	CHECK(grid.data() == storage);
	CheckSymbol(grid, {
		0x1FDC7F, 0x104C41, 0x17425D, 0x17525D, 0x174A5D, 0x104C41, 0x1FD57F,
		0x000100, 0x05D089, 0x1117CA, 0x1BD654, 0x0291C6, 0x136C59, 0x0016A6,
		0x1FCF29, 0x105C78, 0x1750A3, 0x17442A, 0x175195, 0x10476A, 0x1FC557,
	});
}

TEST_CASE("QR.automatic_modes_and_capacity")
{
	static_assert(QR::MinVersion == 1);
	static_assert(QR::MaxVersion == 40);
	CHECK(QR::EncodeText(StringView{}).size() == Size{ 21, 21 });
	CHECK(QR::EncodeBinary({}).size() == Size{ 21, 21 });
	constexpr Byte bytes[]{ Byte{ 'A' }, Byte{ 0 }, Byte{ 'B' } };
	CHECK(QR::EncodeText(U"A\0B"_sv) == QR::EncodeBinary(bytes));
	CHECK(QR::EncodeBinary(Blob{ "A\0B", 3 }) == QR::EncodeBinary(bytes));

	const auto checkCapacity = [](char32 ch, size_t version1, size_t version40)
	{
		CAPTURE(version1, version40);
		CHECK(QR::EncodeText(String(version1, ch)).width() == 21);
		CHECK(QR::EncodeText(String(version1 + 1, ch)).width() == 25);
		CHECK(QR::EncodeText(String(version1 + 1, ch), { .maxVersion = 1 }).isEmpty());
		CHECK(QR::EncodeText(String(version40, ch), { .mask = 7 }).width() == 177);
		CHECK(QR::EncodeText(String(version40 + 1, ch)).isEmpty());
	};
	checkCapacity(U'7', 41, 7089);
	checkCapacity(U'Z', 25, 4296);
	checkCapacity(U'z', 17, 2953);
	const String utf8Limit = String(738, U'😀');
	CHECK(QR::EncodeText(utf8Limit, { .mask = 0 }).width() == 177);
	CHECK(QR::EncodeText(utf8Limit + U"a").isEmpty());

	Grid<bool> grid;
	const std::array<Byte, 2954> binary{};
	REQUIRE(QR::EncodeBinary(std::span{ binary }.first(2953), grid, { .mask = 0 }));
	CHECK(grid.width() == 177);
	CHECK_FALSE(QR::EncodeBinary(binary, grid));
	CHECK(grid.isEmpty());
}

TEST_CASE("QR.options_and_invalid_input")
{
	CHECK(QR::EncodeText(U"1") == QR::EncodeText(U"1", { .errorCorrection = QRErrorCorrection::High }));
	CHECK(QR::EncodeText(U"1") != QR::EncodeText(U"1", { .boostErrorCorrection = false }));
	CHECK(QR::EncodeText(U"1", { .minVersion = 7, .maxVersion = 7 }).width() == 45);
	constexpr QR::EncodeOptions quartile{ .errorCorrection = QRErrorCorrection::Quartile };
	CHECK(QR::EncodeText(String(27, U'1'), quartile).width() == 21);
	CHECK(QR::EncodeText(String(28, U'1'), quartile).width() == 25);
	CHECK(QR::EncodeText(U"x", { .minVersion = 0 }).isEmpty());
	CHECK(QR::EncodeText(U"x", { .maxVersion = 41 }).isEmpty());
	CHECK(QR::EncodeText(U"x", { .minVersion = 2, .maxVersion = 1 }).isEmpty());
	CHECK(QR::EncodeText(U"x", { .mask = -2 }).isEmpty());
	CHECK(QR::EncodeText(U"x", { .mask = 8 }).isEmpty());
	CHECK(QR::EncodeText(U"x", { .errorCorrection = static_cast<QRErrorCorrection>(4) }).isEmpty());
	Grid<bool> grid;
	REQUIRE(QR::EncodeText(U"valid", grid));
	CHECK_FALSE(QR::EncodeText(String(1, char32{ 0xD800 }), grid));
	CHECK(grid.isEmpty());
	CHECK(QR::EncodeText(String(1, char32{ 0x110000 })).isEmpty());
}

TEST_CASE("QR.image")
{
	constexpr StringView text = U"日本語😀";
	const auto grid = QR::EncodeText(text);
	REQUIRE(grid.width() == 21);
	const Image expected{ 232, Arg::generator = [&](int32 x, int32 y)
	{
		const Point cell{ (x / 8 - 4), (y / 8 - 4) };
		return grid.fetch(cell, false) ? Palette::Black : Palette::White;
	} };
	CHECK(QR::MakeImage(grid) == expected);
	Image image = QR::MakeImage(text);
	REQUIRE(image == expected);
	const auto* storage = image.data();
	REQUIRE(QR::MakeImage(U"123", image));
	CHECK(image.data() == storage);
	CHECK(image == QR::MakeImage(QR::EncodeText(U"123")));
	constexpr QR::EncodeOptions options{ .minVersion = 3, .mask = 5 };
	REQUIRE(QR::MakeImage(QR::EncodeText(text, options), image, 3, 0));
	CHECK(image.size() == Size{ 87, 87 });
	CHECK(QR::MakeImage(text, 3, 0, options) == image);

	CHECK_FALSE(QR::MakeImage(grid, image, 0));
	CHECK(image.isEmpty());
	CHECK(QR::MakeImage(grid, 1, -1).isEmpty());
	CHECK(QR::MakeImage(grid, Image::MaxWidth).isEmpty());
	CHECK(QR::MakeImage(grid, 1, std::numeric_limits<int32>::max()).isEmpty());
	CHECK(QR::MakeImage(Grid<bool>{}).isEmpty());
	CHECK(QR::MakeImage(Grid<bool>{ 2, 3 }).isEmpty());
	CHECK(QR::MakeImage(Grid<bool>{ 178, 178 }).isEmpty());
	CHECK(QR::MakeImage(Grid<bool>{ 1, 1, true }, 1, 0) == Image{ 1, Palette::Black });
	image = expected;
	CHECK_FALSE(QR::MakeImage(text, image, 1, 0, { .mask = 8 }));
	CHECK(image.isEmpty());
}

TEST_CASE("QR.svg")
{
	const auto grid = QR::EncodeText(U"Siv3D");
	const SVG svg = QR::MakeSVG(grid);
	REQUIRE(svg.size() == Size{ 29, 29 });
	CHECK(svg.render() == QR::MakeImage(grid, 1));
	CHECK(QR::MakeSVG(Grid<bool>{}).isEmpty());
	CHECK(QR::MakeSVG(Grid<bool>{ 2, 3 }).isEmpty());
	CHECK(QR::MakeSVG(grid, -1).isEmpty());

	const FilePath path = Test::OutputPath(U"qr/code.svg");
	CHECK_FALSE(QR::SaveSVG(U"", grid));
	CHECK_FALSE(QR::SaveSVG(path, Grid<bool>{}));
	CHECK_FALSE(FileSystem::Exists(Test::OutputPath(U"qr")));
	REQUIRE(QR::SaveSVG(path, grid));
	REQUIRE(QR::SaveSVG(path, grid, 0));
	CHECK(SVG{ path }.render() == QR::MakeImage(grid, 1, 0));
	const Blob saved{ path };
	CHECK_FALSE(QR::SaveSVG(path, grid, -1));
	CHECK_FALSE(QR::SaveSVG(path, Grid<bool>{}));
	CHECK(Blob{ path } == saved);
}

# if SIV3D_PLATFORM(MACOS)

TEST_CASE("WriterFaults.QR.SaveSVG", "[.writer-errors]")
{
	Test::WriterFaultInjection fault;
	REQUIRE(fault.arm);
	REQUIRE(fault.hits);
	const auto path = Test::OutputPath(U"qr-faults/code.svg");
	const auto utf8Path = path.toUTF8();
	for (const int32 version : { 1, 12 })
	{
		const auto grid = QR::EncodeText(U"Siv3D", { .minVersion = version });
		REQUIRE(QR::SaveSVG(path, grid));
		for (const int32 kind : { 1, 2, 3, 4 }) // failed write, short write, flush, close
		{
			CAPTURE(version, kind);
			fault.arm(utf8Path.c_str(), kind);
			CHECK_FALSE(QR::SaveSVG(path, grid));
			CHECK(fault.hits() == 1);
		}
	}
}

# endif
