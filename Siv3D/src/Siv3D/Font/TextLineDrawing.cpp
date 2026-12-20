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
# include <Siv3D/FloatQuad.hpp>
# include <Siv3D/FloatRect.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/ScopedCustomShader2D.hpp>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include "CFont.hpp"
# include "GlyphCache/GlyphCacheManager.hpp"
# include "GlyphCache/IGlyphCache.hpp"

namespace s3d
{
	namespace
	{
		// 左右どちらの横書きでも同じキャッシュを使う。字形の順序と位置は配置時に決定済み。
		constexpr ReadingDirection Horizontal = ReadingDirection::LeftToRight;

		void DrawGlyphs(const FontFaceInfo& info, const GlyphCacheManager& atlas, const std::span<const TextLineGlyph> glyphs,
			const Vec2 baseline, const double size, const ColorF& color)
		{
			const double scale = (size / info.baseSize);
			const bool snap = ((info.renderingMethod == FontMethod::Bitmap) && (size == info.baseSize));
			const Float4 diffuse = (info.properties.hasColor ? ColorF{ 1.0, color.a } : color).toFloat4();
			const Texture& texture = atlas.getTexture();
			const Size atlasSize = texture.size();
			const double invWidth = (1.0 / atlasSize.x);
			const double invHeight = (1.0 / atlasSize.y);
			auto* renderer = SIV3D_ENGINE(Renderer2D);

			for (const auto& glyph : glyphs)
			{
				const auto& cached = atlas.get(glyph.glyphIndex, Horizontal);
				const int32 w = cached.textureRegionWidth;
				const int32 h = cached.textureRegionHeight;
				if ((w == 0) || (h == 0))
				{
					continue;
				}

				Vec2 pos = (baseline + glyph.pen + glyph.offset + cached.info.getBase(scale));
				if (snap)
				{
					pos = Math::Round(pos);
				}

				const int32 x = cached.textureRegionLeft;
				const int32 y = cached.textureRegionTop;
				const FloatRect uv{ (x * invWidth), (y * invHeight), ((x + w) * invWidth), ((y + h) * invHeight) };
				renderer->addTexturedQuad(texture, FloatQuad::FromRect(pos.x, pos.y, (w * scale), (h * scale)), uv, diffuse);
			}
		}
	}

	bool CFont::drawTextLines(const std::span<const TextLineRun> runs, const std::span<const TextLineGlyph> glyphs,
		const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color)
	{
		auto& fonts = m_runFonts;
		fonts.clear();
		fonts.reserve(runs.size());
		const Font* currentFont = nullptr;
		FontData* data = nullptr;
		// 文字送りでは最後の区間の途中までが渡される。準備と描画に同じ字形列を使う。
		const auto visibleGlyphs = [glyphs](const TextLineRun& run)
		{
			return glyphs.subspan(run.firstGlyph, Min(run.glyphCount, (glyphs.size() - run.firstGlyph)));
		};

		// 同じ書体が離れた区間にも現れる。全区間の字形を揃えてからアトラスを転送する。
		for (const auto& run : runs)
		{
			if (run.glyphCount == 0)
			{
				fonts.push_back({});
				continue;
			}

			if ((not currentFont) || (currentFont->id() != run.font.id()))
			{
				currentFont = &run.font;
				data = m_fonts[run.font.id()];
			}
			const auto& info = data->getInfo();
			auto& atlas = data->getGlyphCache().getManager();
			fonts.push_back({ &info, &atlas });
			const bool bitmap = (info.renderingMethod == FontMethod::Bitmap);
			for (const auto& glyph : visibleGlyphs(run))
			{
				const bool cached = (bitmap ? atlas.cacheBitmapGlyph(*data, glyph.glyphIndex, Horizontal)
					: atlas.cacheMSDFGlyph(*data, glyph.glyphIndex, Horizontal));
				if (not cached)
				{
					return false;
				}
			}
		}

		// 更新済みのアトラスは再転送されない。失敗時は行の一部だけを描画しない。
		for (const auto& font : fonts)
		{
			if (font.atlas && (not font.atlas->updateTexture()))
			{
				return false;
			}
		}

		Optional<ScopedCustomShader2D> shader;
		const PixelShader* active = nullptr;
		Vec2 baseline = pos;
		size_t nextLine = 0;
		for (size_t i = 0; i < runs.size(); ++i)
		{
			// 空行が続く場合は同じ firstRun の最後の行が描画対象。
			while ((nextLine < lines.size()) && (lines[nextLine].firstRun == i))
			{
				baseline = (pos + lines[nextLine++].baseline);
			}
			const auto& run = runs[i];
			const auto& font = fonts[i];
			if ((not font.info) && (not run.icon))
			{
				continue;
			}

			const FontMethod method = (font.info ? font.info->renderingMethod : FontMethod::Bitmap);
			const auto& ps = m_shader->getFontShader(method, TextStyle::Type::Default);
			if (active != &ps)
			{
				shader.emplace(ps);
				active = &ps;
			}

			const ColorF runColor = (color * run.color);
			if (run.icon)
			{
				run.icon.drawBase(run.size, (baseline + run.pen), runColor);
			}
			else
			{
				DrawGlyphs(*font.info, *font.atlas, visibleGlyphs(run), baseline, run.size, runColor);
			}
		}

		return true;
	}
}
