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

# pragma once
# include <array>
# include "IEmoji.hpp"
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>
# include <Siv3D/Font/GlyphRenderer/BitmapGlyphRenderer.hpp>

namespace s3d
{
	class CEmoji final : public ISiv3DEmoji
	{
	public:

		~CEmoji() override;

		void init() override;

		bool hasGlyph(StringView emoji) const override;

		GlyphIndex getGlyphIndex(StringView emoji) const override;

		Image render(GlyphIndex glyphIndex, int32 size) override;

		Image renderSilhouette(GlyphIndex glyphIndex, int32 size) override;

		Array<Image> renderBatch(std::span<const StringView> emojis, int32 size, bool silhouette) override;

	private:

		// HarfBuzz が参照するマップは描画用フォントより長く保持する。
		ReadOnlyMemoryMappedFile m_file;

		hb_buffer_t* m_hbBuffer = nullptr;

		std::unique_ptr<COLRv1Renderer> m_renderer;

		mutable std::array<char32, 16> m_lastEmoji{};

		mutable size_t m_lastLength = 0;

		mutable GlyphIndex m_lastGlyphIndex = GlyphIndexNotdef;
	};
}
