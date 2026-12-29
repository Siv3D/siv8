# pragma once

namespace
{
	void CapturePages(const size_t sheetCount, const size_t sceneCount, const auto& drawPage)
	{
		constexpr int32 CompressionLevel = 6;
		Scene::SetFixedDeltaTime(60_Hz);
		if (not System::Update()) { throw Error{ U"Cannot start capture" }; }

		for (size_t page = 0; page < (sheetCount + sceneCount); ++page)
		{
			drawPage(page);
			ScreenCapture::RequestCurrentFrame();
			if ((not System::Update()) || (not ScreenCapture::HasNewFrame()))
			{
				throw Error{ U"Cannot capture page {}"_fmt(page) };
			}

			// Repeated glyphs on a flat background compress well without row filters.
			const Image& image = ScreenCapture::GetFrame();
			Blob png = image.encodePNG(PNGFilter::None_, CompressionLevel);
			if (page >= sheetCount)
			{
				// Game scenes may also contain gradients and textured backgrounds.
				Blob filtered = image.encodePNG(PNGFilter::All, CompressionLevel);
				if (filtered.size() < png.size())
				{
					png = std::move(filtered);
				}
			}
			if (png.empty() || (not png.save(U"page-{}.png"_fmt(page))))
			{
				throw Error{ U"Cannot save page {}"_fmt(page) };
			}
		}
	}
}
