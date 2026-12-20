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

# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Indexed.hpp>
# include <Siv3D/TextStyle.hpp>
# include <Siv3D/ITextEffect.hpp>
# include <Siv3D/GlyphContext.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "BitmapGlyphCache.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	preload
	//
	////////////////////////////////////////////////////////////////

	bool BitmapGlyphCache::preload(FontData& font, const std::span<const ResolvedGlyph> resolvedGlyphs, const uint32 fontIndex, const ReadingDirection readingDirection)
	{
		for (const auto& resolvedGlyph : resolvedGlyphs)
		{
			// このフォントの担当外のグリフはスキップする
			if (resolvedGlyph.fontIndex != fontIndex)
			{
				continue;
			}

			// 未キャッシュのグリフをキャッシュする
			if (not m_glyphCacheManager.cacheBitmapGlyph(font, resolvedGlyph.glyphIndex, readingDirection))
			{
				return false;
			}
		}

		return m_glyphCacheManager.updateTexture();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getTexture
	//
	////////////////////////////////////////////////////////////////

	const Texture& BitmapGlyphCache::getTexture() noexcept
	{
		return m_glyphCacheManager.getTexture();
	}

	////////////////////////////////////////////////////////////////
	//
	//	processVertical
	//
	////////////////////////////////////////////////////////////////

	RectF BitmapGlyphCache::processVertical(const TextOperation textOperation, FontData& font, const StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const Vec2& pos, const double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, const bool isColorGlyph, const ReadingDirection readingDirection)
	{
		if (not preload(font, resolvedGlyphs, 0, readingDirection))
		{
			return{};
		}

		const bool isDraw = (textOperation == TextOperation::Draw);
		const auto& info = font.getInfo();
		const double scale = (fontSize / info.baseSize);
		const bool pixelPerfect = (fontSize == info.baseSize);

		const Vec2 basePos{ pos };
		Vec2 penPos{ basePos };
		double yMax = basePos.y;
		double advance = 0.0;

		int32 lineCount = 1;
		const int32 totalGlyphCount = static_cast<int32>(resolvedGlyphs.size());

		for (auto&& [index, resolvedGlyph] : Indexed(resolvedGlyphs))
		{
			// タブ, 空白, 制御文字
			if (const char32 ch = s[resolvedGlyph.pos];
				IsControl(ch))
			{
				ConsumeControlCharacterVertical(ch, penPos, advance, lineCount, basePos, scale, textStyle.lineSpacing, info);
				yMax = Max(yMax, penPos.y);
				continue;
			}

			penPos.y += std::exchange(advance, 0.0);

			// フォールバックフォント
			if (resolvedGlyph.fontIndex != 0)
			{
				const size_t fallbackIndex = (resolvedGlyph.fontIndex - 1);

				Vec2 nextPos = penPos;
				auto [h, adv] = (isDraw? SIV3D_ENGINE(Font)->drawBaseFallback(font.getFallbackFontID(fallbackIndex), resolvedGlyph, nextPos, fontSize, textStyle, textEffect, index, totalGlyphCount, readingDirection)
					: SIV3D_ENGINE(Font)->regionBaseFallback(font.getFallbackFontID(fallbackIndex), resolvedGlyph, nextPos, fontSize, textStyle, readingDirection));

				yMax = Max(yMax, (penPos.y + h));
				advance = adv;
				penPos.y += h;
				continue;
			}

			const auto& cache = m_glyphCacheManager.get(resolvedGlyph.glyphIndex, readingDirection);
			const int32 bufferThickness = m_glyphCacheManager.getBufferThickness();
			double h = 0.0;
			{
				const TextureRegion textureRegion = m_glyphCacheManager.getTexture()(cache.textureRegionLeft, cache.textureRegionTop, cache.textureRegionWidth, cache.textureRegionHeight);		
				const Vec2 posOffset{ (cache.info.left - bufferThickness), (cache.info.top - bufferThickness) };
				const Vec2 drawPos = (penPos + posOffset * scale);
				const double top = penPos.y;
				const double bottom = (top + ((cache.info.top + textureRegion.size.y) * scale));

				if (pixelPerfect)
				{
					const Vec2 drawPosRounded = Math::Round(drawPos);
					
					if (isDraw)
					{
						textEffect.draw(textureRegion, GlyphContext{ drawPosRounded, index, totalGlyphCount, top, bottom, readingDirection, isColorGlyph });
					}

					h = textureRegion.region(drawPosRounded).h;
				}
				else
				{
					if (isDraw)
					{
						textEffect.draw(textureRegion.scaled(scale), GlyphContext{ drawPos, index, totalGlyphCount, top, bottom, readingDirection, isColorGlyph });
					}

					h = textureRegion.scaled(scale).region(drawPos).h;
				}

				h += (posOffset.y * scale);
			}

			yMax = Max(yMax, (penPos.y + h));
			advance = (Max((cache.info.advance * scale + textStyle.characterSpacing), 0.0) - h);
			penPos.y += h;
		}

		const double right = (basePos.x + (info.height() * scale * 0.5));
		const double left = (right - (info.height() * scale * textStyle.lineSpacing * lineCount));
		const double top = pos.y;
		const double bottom = yMax;
		return{ left, top, (right - left), (bottom - top) };
	}

	////////////////////////////////////////////////////////////////
	//
	//	processVerticalFallback
	//
	////////////////////////////////////////////////////////////////

	std::pair<double, double> BitmapGlyphCache::processVerticalFallback(const TextOperation textOperation, FontData& font, const ResolvedGlyph& resolvedGlyph, const Vec2& pos, const double fontSize, const TextStyle& textStyle, const ITextEffect& textEffect, const int32 index, const int32 totalGlyphCount, const bool isColorGlyph, const ReadingDirection readingDirection)
	{
		if (not preload(font, { &resolvedGlyph, 1 }, resolvedGlyph.fontIndex, readingDirection))
		{
			return{};
		}

		const bool isDraw = (textOperation == TextOperation::Draw);
		const auto& info = font.getInfo();
		const double scale = (fontSize / info.baseSize);
		const bool pixelPerfect = (fontSize == info.baseSize);

		const Vec2 basePos{ pos };
		Vec2 penPos{ basePos };
		double advance = 0.0;
		double h = 0.0;

		{
			const auto& cache = m_glyphCacheManager.get(resolvedGlyph.glyphIndex, readingDirection);
			{
				const TextureRegion textureRegion = m_glyphCacheManager.getTexture()(cache.textureRegionLeft, cache.textureRegionTop, cache.textureRegionWidth, cache.textureRegionHeight);
				const int32 bufferThickness = m_glyphCacheManager.getBufferThickness();
				const Vec2 posOffset{ (cache.info.left - bufferThickness), (cache.info.top - bufferThickness) };
				const Vec2 drawPos = (penPos + posOffset * scale);
				const double top = penPos.y;
				const double bottom = (top + ((cache.info.top + textureRegion.size.y) * scale));

				if (pixelPerfect)
				{
					const Vec2 drawPosRounded = Math::Round(drawPos);
					
					if (isDraw)
					{
						textEffect.draw(textureRegion, GlyphContext{ drawPosRounded, index, totalGlyphCount, top, bottom, readingDirection, isColorGlyph });
					}
					
					h = textureRegion.region(drawPosRounded).h;
				}
				else
				{
					if (isDraw)
					{
						textEffect.draw(textureRegion.scaled(scale), GlyphContext{ drawPos, index, totalGlyphCount, top, bottom, readingDirection, isColorGlyph });
					}

					h = textureRegion.scaled(scale).region(drawPos).h;
				}

				h += (posOffset.y * scale);
			}

			advance = (Max((cache.info.advance * scale + textStyle.characterSpacing), 0.0) - h);
		}

		return{ h, advance };
	}

	////////////////////////////////////////////////////////////////
	//
	//	getXAdvances
	//
	////////////////////////////////////////////////////////////////

	Array<double> BitmapGlyphCache::getXAdvances(FontData& font, const StringView s, const Array<ResolvedGlyph>& resolvedGlyphs, const double fontSize)
	{
		constexpr ReadingDirection readingDirection = ReadingDirection::LeftToRight;

		if (not preload(font, resolvedGlyphs, 0, readingDirection))
		{
			return{};
		}

		return m_glyphCacheManager.getXAdvances(font, s, resolvedGlyphs, fontSize, readingDirection);
	}

	////////////////////////////////////////////////////////////////
	//
	//	xAdvanceFallback
	//
	////////////////////////////////////////////////////////////////

	double BitmapGlyphCache::xAdvanceFallback(FontData& font, const ResolvedGlyph& resolvedGlyph, const double fontSize)
	{
		constexpr ReadingDirection readingDirection = ReadingDirection::LeftToRight;

		if (not preload(font, { &resolvedGlyph, 1 }, resolvedGlyph.fontIndex, readingDirection))
		{
			return 0.0;
		}

		const auto& info = font.getInfo();
		const double scale = (fontSize / info.baseSize);
		const auto& cache = m_glyphCacheManager.get(resolvedGlyph.glyphIndex, readingDirection);
		return (cache.info.advance * scale);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setBufferThickness
	//
	////////////////////////////////////////////////////////////////

	void BitmapGlyphCache::setBufferThickness(const int32 thickness)
	{
		m_glyphCacheManager.setBufferThickness(thickness);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBufferThickness
	//
	////////////////////////////////////////////////////////////////

	int32 BitmapGlyphCache::getBufferThickness() const noexcept
	{
		return m_glyphCacheManager.getBufferThickness();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGlyph
	//
	////////////////////////////////////////////////////////////////

	std::pair<GlyphInfo, TextureRegion> BitmapGlyphCache::getGlyph(const GlyphIndex glyphIndex, const ReadingDirection readingDirection)
	{
		const auto& cache = m_glyphCacheManager.get(glyphIndex, readingDirection);
		const TextureRegion textureRegion = m_glyphCacheManager.getTexture()(cache.textureRegionLeft, cache.textureRegionTop, cache.textureRegionWidth, cache.textureRegionHeight);
		return{ cache.info, textureRegion };
	}
}
