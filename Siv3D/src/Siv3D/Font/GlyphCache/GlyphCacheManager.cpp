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

# include <Siv3D/Char.hpp>
# include "GlyphCacheManager.hpp"
# include "../FontData.hpp"

namespace s3d
{
	namespace
	{
		inline constexpr InternalGlyphIndex VerticalGlyphFlag = (1u << 31);

		[[nodiscard]]
		constexpr InternalGlyphIndex AsVerticalGlyphIndex(const InternalGlyphIndex glyphIndex) noexcept
		{
			return (glyphIndex | VerticalGlyphFlag);
		}

		[[nodiscard]]
		constexpr InternalGlyphIndex AsInternalGlyphIndex(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) noexcept
		{
			if (readingDirection == ReadingDirection::TopToBottom)
			{
				return AsVerticalGlyphIndex(glyphIndex);
			}
			else
			{
				return glyphIndex;
			}
		}

		[[nodiscard]]
		static constexpr Size CalculateInitialBitmapSize(const int32 fontBaseSize) noexcept
		{
			const int32 width =
				(fontBaseSize <= 16) ? 512 :
				(fontBaseSize <= 32) ? 768 :
				(fontBaseSize <= 48) ? 1024 :
				(fontBaseSize <= 64) ? 1536 :
				(fontBaseSize <= 256) ? 2048 : 4096;

			const int32 height = (fontBaseSize <= 256) ? 256 : 512;

			return{ width, height };
		}
	}

	void GlyphCacheManager::setBufferThickness(const int32 bufferThickness) noexcept
	{
		m_bufferThickness = Max(0, bufferThickness);
	}

	int32 GlyphCacheManager::getBufferThickness() const noexcept
	{
		return m_bufferThickness;
	}

	const GlyphCache& GlyphCacheManager::get(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		return m_glyphTable.find(AsInternalGlyphIndex(glyphIndex, readingDirection))->second;
	}

	const Texture& GlyphCacheManager::getTexture() const noexcept
	{
		return m_texture;
	}

	bool GlyphCacheManager::cache(FontData& font, const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		if (m_image.isEmpty())
		{
			m_image.resize(CalculateInitialBitmapSize(font.getInfo().baseSize), BackgroundColor);
			m_isDirty = true;
			(void)cache(font, GlyphIndexNotdef, ReadingDirection::LeftToRight);
			(void)cache(font, GlyphIndexNotdef, ReadingDirection::TopToBottom);
		}

		const InternalGlyphIndex index = AsInternalGlyphIndex(glyphIndex, readingDirection);
		if (m_glyphTable.contains(index))
		{
			return true;
		}

		// 同じ字形の縦・横のメトリクスを別々に要求されても画像と既存の余白を共有する。
		const auto it = m_glyphTable.find(index ^ VerticalGlyphFlag);
		const GlyphCache* other = ((it != m_glyphTable.end()) ? &it->second : nullptr);
		if (font.getInfo().renderingMethod == FontMethod::Bitmap)
		{
			const auto glyph = font.generateBitmapGlyphByGlyphIndex(glyphIndex, readingDirection);
			return ((glyph.glyphIndex == glyphIndex) && cacheGlyph(index, glyph.image, glyph, other));
		}
		const auto glyph = font.generateMSDFGlyphByGlyphIndex(glyphIndex, (other ? other->info.bufferThickness : m_bufferThickness), readingDirection);
		return ((glyph.glyphIndex == glyphIndex) && cacheGlyph(index, glyph.image, glyph, other));
	}

	bool GlyphCacheManager::preload(FontData& font, const StringView text, const std::span<const ResolvedGlyph> glyphs,
		const uint32 fontIndex, const ReadingDirection readingDirection)
	{
		for (const auto& glyph : glyphs)
		{
			if ((glyph.fontIndex == fontIndex) && (not IsControl(text[glyph.pos])) && (not cache(font, glyph.glyphIndex, readingDirection)))
			{
				return false;
			}
		}
		return updateTexture();
	}

	std::pair<GlyphInfo, TextureRegion> GlyphCacheManager::getGlyph(const GlyphIndex glyphIndex, const ReadingDirection readingDirection) const
	{
		const auto& glyph = get(glyphIndex, readingDirection);
		return{ glyph.info, m_texture(glyph.textureRegionLeft, glyph.textureRegionTop, glyph.textureRegionWidth, glyph.textureRegionHeight) };
	}

	bool GlyphCacheManager::updateTexture()
	{
		if (not m_isDirty)
		{
			return true;
		}

		if (m_texture.size() == m_image.size())
		{
			if (not m_texture.fill(m_image))
			{
				return false;
			}
		}
		else
		{
			DynamicTexture texture{ m_image };
			if (not texture)
			{
				return false;
			}

			m_texture = std::move(texture);
		}

		m_isDirty = false;
		return true;
	}

	bool GlyphCacheManager::cacheGlyph(const InternalGlyphIndex internalGlyphIndex, const Image& glyphImage,
		const GlyphInfo& glyphInfo, const GlyphCache* other)
	{
		if (other && (Size{ other->textureRegionWidth, other->textureRegionHeight } == glyphImage.size()))
		{
			GlyphCache cache = *other;
			cache.info = glyphInfo;
			m_glyphTable.emplace(internalGlyphIndex, cache);
			return true;
		}

		const int32 glyphWidth	= glyphImage.width();
		const int32 glyphHeight	= glyphImage.height();

		// 収まらないグリフで次の書き込み位置が変わらないよう、配置を先に決める。
		Point pos{ (m_penPos.x + m_padding), m_penPos.y };
		int32 rowHeight = m_currentMaxHeight;
		if (m_image.width() < (pos.x + glyphWidth + m_padding))
		{
			if (m_image.width() < (glyphWidth + m_padding * 2))
			{
				return false;
			}

			pos.x = m_padding;
			pos.y += (rowHeight + m_padding * 2);
			rowHeight = 0;
		}

		const int32 requiredHeight = (pos.y + glyphHeight + m_padding);
		if (m_image.height() < requiredHeight)
		{
			const int32 newBitmapHeight = ((requiredHeight + 255) / 256 * 256);
			if (MaxHeight < newBitmapHeight)
			{
				return false;
			}

			m_image.resizeHeight(newBitmapHeight, BackgroundColor);
		}

		glyphImage.overwrite(m_image, pos);
		m_isDirty = true;

		// キャッシュテーブルの更新
		{
			GlyphCache cache;
			cache.info = glyphInfo;
			cache.textureRegionLeft		= static_cast<int16>(pos.x);
			cache.textureRegionTop		= static_cast<int16>(pos.y);
			cache.textureRegionWidth	= static_cast<int16>(glyphWidth);
			cache.textureRegionHeight	= static_cast<int16>(glyphHeight);
			m_glyphTable.emplace(internalGlyphIndex, cache);
		}

		m_penPos = { (pos.x + glyphWidth + m_padding), pos.y };
		m_currentMaxHeight = Max(rowHeight, glyphHeight);

		return true;
	}
}
