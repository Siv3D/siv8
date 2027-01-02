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

static_assert(requires (const PDFDocument& document, RenderedPDFPage& page)
{
	{ document.renderPage(0) } -> std::same_as<RenderedPDFPage>;
	{ document.renderPage(0, page) } -> std::same_as<bool>;
});

namespace
{
	// A 4 x 2 page with a 50%-opaque red rectangle covering the left half.
	constexpr std::string_view TestPDF =
		"%PDF-1.4\n"
		"1 0 obj\n<</Type/Catalog/Pages 2 0 R>>\nendobj\n"
		"2 0 obj\n<</Type/Pages/Kids[3 0 R]/Count 1>>\nendobj\n"
		"3 0 obj\n<</Type/Page/Parent 2 0 R/MediaBox[0 0 4 2]/Resources<</ExtGState<</GS<</ca 0.5>>>>>>/Contents 4 0 R>>\nendobj\n"
		"4 0 obj\n<</Length 29>>\nstream\n/GS gs 1 0 0 rg 0 0 2 2 re f\nendstream\nendobj\n"
		"xref\n0 5\n0000000000 65535 f \n0000000009 00000 n \n0000000054 00000 n \n0000000105 00000 n \n0000000223 00000 n \n"
		"trailer\n<</Size 5/Root 1 0 R>>\nstartxref\n299\n%%EOF\n";
}

TEST_CASE("RenderedPDFPage.scale")
{
	const PDFDocument document{ MemoryViewReader{ TestPDF.data(), TestPDF.size() } };
	REQUIRE(document.pageCount() == 1);

	CHECK(document.getPageSize(0, 1.25) == Size{ 5, 3 });
	CHECK(document.renderPage(0, { .scale = 1.25 }).size() == Size{ 5, 3 });
	CHECK(document.getPageSize(0, 0.0) == Size{ 1, 1 });
	CHECK(document.renderPage(0, { .scale = -1e10 }).size() == Size{ 1, 1 });
	CHECK(document.getPageSize(0, Math::QNaN) == Size{ 1, 1 });

	// Check dimensions beyond int32 without allocating a maximum-size image.
	CHECK(document.getPageSize(0, 1e10) == Size{ Image::MaxWidth, Image::MaxHeight });
}

TEST_CASE("RenderedPDFPage.alpha")
{
	const PDFDocument document{ MemoryViewReader{ TestPDF.data(), TestPDF.size() } };
	REQUIRE(document.pageCount() == 1);

	RenderedPDFPage straight;
	for (const Color bg : { Color{ 0, 0 }, Color{ 0, 0, 255, 128 }, Color{ 255 } })
	{
		CAPTURE(bg);
		const RenderedPDFPage page = document.renderPage(0, { .backgroundColor = bg });
		REQUIRE(page.size() == Size{ 4, 2 });
		REQUIRE(document.renderPage(0, straight, { .backgroundColor = bg, .premultiplyAlpha = PremultiplyAlpha::No }));
		REQUIRE(straight.size() == page.size());
		CHECK(straight.image[1][3] == bg);
		CHECK(page.image[1][3] == bg.premultiplied());
		const Color ink = straight.image[0][0];
		CHECK(Abs((2 * ink.a) - (255 + bg.a)) <= 2);
		CHECK(ink.r > ink.b);
		CHECK(page.image[0][0] == ink.premultiplied());
	}
}

TEST_CASE("RenderedPDFPage::clear")
{
	RenderedPDFPage page{
		.image = Image{ 3, 2 },
		.scale = 2.0,
		.rotation = 1,
		.links = { PDFLinkInfo{} },
	};

	CHECK(static_cast<bool>(page));
	CHECK_FALSE(page.isEmpty());
	CHECK((page.size() == Size{ 3, 2 }));

	page.clear();

	CHECK_FALSE(static_cast<bool>(page));
	CHECK(page.isEmpty());
	CHECK((page.size() == Size{ 0, 0 }));
	CHECK(page.scale == 1.0);
	CHECK(page.rotation == 0);
	CHECK(page.links.isEmpty());
}
