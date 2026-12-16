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
