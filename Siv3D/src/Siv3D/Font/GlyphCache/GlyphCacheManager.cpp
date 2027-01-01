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

# include <span>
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

	const GlyphCache* GlyphCacheManager::cache(FontData& font, const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		const InternalGlyphIndex index = AsInternalGlyphIndex(glyphIndex, readingDirection);
		if (const auto it = m_glyphTable.find(index); it != m_glyphTable.end())
		{
			return &it->second;
		}

		const auto& info = font.getInfo();
		if (readingDirection == ReadingDirection::TopToBottom)
		{
			// 縦用の置換は字形番号の解決時に済んでいる。同じ番号の画像と生成時の余白を共有する。
			const auto* horizontal = cache(font, glyphIndex, ReadingDirection::LeftToRight);
			if (not horizontal)
			{
				return nullptr;
			}

			// CFF などは縦書き指定でのみ縦位置を合成する。画像の再生成は不要。
			const auto face = font.getFace();
			if (not LoadGlyphForImage(face, glyphIndex, info, info.renderingMethod, readingDirection))
			{
				return nullptr;
			}

			GlyphCache vertical = *horizontal;
			if ((info.renderingMethod == FontMethod::MSDF) && (vertical.textureRegionWidth == 0))
			{
				// 輪郭のない MSDF は原点を動かさず、縦送りだけを持つ。
				vertical.info.advance = (face->glyph->metrics.vertAdvance / 64.0f);
			}
			else
			{
				SetVerticalGlyphMetrics(vertical.info, face->glyph->metrics, info.properties.isCOLRv1);
			}
			return &m_glyphTable.emplace(index, vertical).first->second;
		}

		if (info.renderingMethod == FontMethod::Bitmap)
		{
			const auto glyph = font.generateBitmapGlyphByGlyphIndex(glyphIndex, readingDirection);
			return (glyph ? cacheGlyph(info.baseSize, glyph->image, *glyph) : nullptr);
		}
		const auto glyph = font.generateMSDFGlyphByGlyphIndex(glyphIndex, m_bufferThickness, readingDirection);
		return (glyph ? cacheGlyph(info.baseSize, glyph->image, *glyph) : nullptr);
	}

	Glyph GlyphCacheManager::getGlyph(const GlyphCache& glyph, const char32 codePoint) const
	{
		return Glyph{ glyph.info, m_texture, glyph.uvRect(m_invSize), Size{ glyph.textureRegionWidth, glyph.textureRegionHeight }, codePoint };
	}

	bool GlyphCacheManager::updateTexture()
	{
		if (not m_dirty)
		{
			return true;
		}

		if (m_texture.size() == m_image.size())
		{
			// アトラス内の先頭画素と元の行間隔をそのまま使い、転送用の切り出しを省く。
			const auto pixels = std::span{ m_image }.subspan(m_dirty.y * m_image.width() + m_dirty.x);
			if (not m_texture.fillRegion(std::as_bytes(pixels), m_image.bytesPerRow(), m_dirty))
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
			m_invSize = Vec2{ (1.0 / m_image.width()), (1.0 / m_image.height()) };
		}

		// 失敗時は次回の更新でも未転送分を含める。
		m_dirty = Rect{ 0, 0 };
		return true;
	}

	const GlyphCache* GlyphCacheManager::cacheGlyph(const int32 baseSize, const Image& glyphImage, const GlyphInfo& glyphInfo)
	{
		GlyphCache glyph;
		glyph.info = glyphInfo;
		const Size size = (m_image ? m_image.size() : CalculateInitialBitmapSize(baseSize));
		if (not glyphImage)
		{
			// 空白にも描画用のテクスチャを返すが、配置領域を消費せず、既存の画像は再転送しない。
			if (not m_image)
			{
				m_image.resize(size, BackgroundColor);
				m_dirty = Rect{ size };
			}
			return &m_glyphTable.emplace(glyphInfo.glyphIndex, glyph).first->second;
		}

		const int32 glyphWidth	= glyphImage.width();
		const int32 glyphHeight	= glyphImage.height();

		// 収まらないグリフで次の書き込み位置が変わらないよう、配置を先に決める。
		Point pos{ (m_penPos.x + Padding), m_penPos.y };
		int32 rowHeight = m_currentMaxHeight;
		if (size.x < (pos.x + glyphWidth + Padding))
		{
			if (size.x < (glyphWidth + Padding * 2))
			{
				return nullptr;
			}

			pos.x = Padding;
			pos.y += (rowHeight + Padding * 2);
			rowHeight = 0;
		}

		const int32 requiredHeight = (pos.y + glyphHeight + Padding);
		if (MaxHeight < requiredHeight)
		{
			return nullptr;
		}

		const int32 newHeight = Max(size.y, ((requiredHeight + 255) / 256 * 256));
		if (not m_image)
		{
			m_image.resize(size.x, newHeight, BackgroundColor);
		}
		else if (size.y < newHeight)
		{
			m_image.resizeHeight(newHeight, BackgroundColor);
		}

		glyphImage.overwrite(m_image, pos);
		const Rect added{ pos, glyphImage.size() };
		if (m_dirty)
		{
			m_dirty = Rect::FromPoints(
				{ Min(m_dirty.x, added.x), Min(m_dirty.y, added.y) },
				{ Max(m_dirty.rightX(), added.rightX()), Max(m_dirty.bottomY(), added.bottomY()) });
		}
		else
		{
			m_dirty = added;
		}

		m_penPos = { (pos.x + glyphWidth + Padding), pos.y };
		m_currentMaxHeight = Max(rowHeight, glyphHeight);

		glyph.textureRegionLeft		= static_cast<int16>(pos.x);
		glyph.textureRegionTop		= static_cast<int16>(pos.y);
		glyph.textureRegionWidth	= static_cast<int16>(glyphWidth);
		glyph.textureRegionHeight	= static_cast<int16>(glyphHeight);
		return &m_glyphTable.emplace(glyphInfo.glyphIndex, glyph).first->second;
	}
}
