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
# include <Siv3D/Common.hpp>
# include <Siv3D/HashMap.hpp>
# include <Siv3D/Glyph.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/DynamicTexture.hpp>
# include <Siv3D/ReadingDirection.hpp>
# include <Siv3D/Rect.hpp>

namespace s3d
{
	class FontData;

	using InternalGlyphIndex = uint32;

	struct GlyphCache
	{
		GlyphInfo info;

		int16 textureRegionLeft = 0;

		int16 textureRegionTop = 0;

		int16 textureRegionWidth = 0;

		int16 textureRegionHeight = 0;

		[[nodiscard]]
		FloatRect uvRect(Vec2 invSize) const noexcept
		{
			const int32 x = textureRegionLeft;
			const int32 y = textureRegionTop;
			return{ (x * invSize.x), (y * invSize.y), ((x + textureRegionWidth) * invSize.x), ((y + textureRegionHeight) * invSize.y) };
		}
	};

	class GlyphCacheManager
	{
	public:

		GlyphCacheManager() = default;

		void setBufferThickness(int32 bufferThickness) noexcept;

		int32 getBufferThickness() const noexcept;

		const GlyphCache& get(GlyphIndex glyphIndex, ReadingDirection readingDirection) const;

		const Texture& getTexture() const noexcept;

		// 返したポインタは、次に同じ書体へ別のグリフを追加するまで有効。
		[[nodiscard]]
		const GlyphCache* cache(FontData& font, GlyphIndex glyphIndex, ReadingDirection readingDirection);

		[[nodiscard]]
		Glyph getGlyph(const GlyphCache& glyph, char32 codePoint = U'\0') const;

		[[nodiscard]]
		bool updateTexture();

	private:

		static constexpr int32 MaxHeight = 4096;

		static constexpr Color BackgroundColor{ 0, 0 };

		HashMap<InternalGlyphIndex, GlyphCache> m_glyphTable;

		DynamicTexture m_texture;

		Image m_image;

		int32 m_bufferThickness = 0;

		static constexpr int32 Padding = 1;

		Point m_penPos{ 0, Padding };

		int32 m_currentMaxHeight = 0;

		Rect m_dirty{ 0, 0 };

		Vec2 m_invSize{ 0, 0 };

		[[nodiscard]]
		const GlyphCache* cacheGlyph(int32 baseSize, const Image& glyphImage, const GlyphInfo& glyphInfo);
	};
}
