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
# include "IEmoji.hpp"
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

	private:

		FT_Face m_face = nullptr;

		hb_font_t* m_hbFont = nullptr;

		hb_buffer_t* m_hbBuffer = nullptr;

		std::unique_ptr<COLRv1Renderer> m_renderer;
	};
}
