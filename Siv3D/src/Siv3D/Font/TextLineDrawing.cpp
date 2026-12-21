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
# include <Siv3D/GlyphContext.hpp>
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/ITextEffect.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/ScopedCustomShader2D.hpp>
# include <Siv3D/TextLayout.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include "CFont.hpp"
# include "DrawableTextDrawing.hpp"
# include "GlyphCache/GlyphCacheManager.hpp"

namespace s3d
{
	namespace
	{
		// 縦書きも HarfBuzz の位置補正は横書きの字形原点を指す。縦用のベアリングを二重に加えない。
		constexpr ReadingDirection Horizontal = ReadingDirection::LeftToRight;

		[[nodiscard]]
		Vec2 GlyphPosition(const GlyphCache& glyph, const Vec2 baseline, const double scale, const bool snap)
		{
			const Vec2 pos = (baseline + glyph.info.getBase(scale));
			return (snap ? Math::Round(pos) : pos);
		}

		[[nodiscard]]
		FloatRect GlyphUV(const GlyphCache& glyph, const Vec2 invSize)
		{
			const int32 x = glyph.textureRegionLeft;
			const int32 y = glyph.textureRegionTop;
			return{ (x * invSize.x), (y * invSize.y), ((x + glyph.textureRegionWidth) * invSize.x), ((y + glyph.textureRegionHeight) * invSize.y) };
		}

		// エフェクトから別の DrawableText を描く場合、シェーダの復元だけでは外側の定数は戻らない。
		thread_local const DrawableTextDrawing* ActiveMSDFDrawing = nullptr;

		// 文字送りでは末尾の区間の途中までが渡される。準備と描画に同じ字形列を使う。
		[[nodiscard]]
		std::span<const TextLineGlyph> VisibleGlyphs(const std::span<const TextLineGlyph> glyphs, const TextLineRun& run)
		{
			return glyphs.subspan(run.firstGlyph, Min(run.glyphCount, (glyphs.size() - run.firstGlyph)));
		}

		void DrawGlyphs(const FontFaceInfo& info, const GlyphCacheManager& atlas, const std::span<const TextLineGlyph> glyphs,
			const Vec2 baseline, const double size, const ColorF& color)
		{
			const double scale = (size / info.baseSize);
			const bool snap = ((info.renderingMethod == FontMethod::Bitmap) && (size == info.baseSize));
			const Float4 diffuse = (info.properties.hasColor ? ColorF{ 1.0, color.a } : color).toFloat4();
			const Texture& texture = atlas.getTexture();
			const Size atlasSize = texture.size();
			const Vec2 invSize{ (1.0 / atlasSize.x), (1.0 / atlasSize.y) };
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

				const Vec2 pos = GlyphPosition(cached, (baseline + glyph.pen + glyph.offset), scale, snap);
				renderer->addTexturedQuad(texture, FloatQuad::FromRect(pos.x, pos.y, (w * scale), (h * scale)), GlyphUV(cached, invSize), diffuse);
			}
		}
	}

	DrawableTextDrawing::DrawableTextDrawing(FontData& primary, const TextStyle& style, const double size, const ITextEffect& effect,
		const ReadingDirection direction, const int32 totalGlyphCount)
		: m_style{ style }
		, m_effect{ effect }
		, m_size{ size }
		, m_direction{ direction }
		, m_totalGlyphCount{ totalGlyphCount }
	{
		m_primary.data = &primary;
	}

	DrawableTextDrawing::~DrawableTextDrawing()
	{
		if (m_msdfBaseSize)
		{
			ActiveMSDFDrawing = m_previousMSDF;
			if (m_previousMSDF)
			{
				Graphics2D::SetMSDFParameters(m_previousMSDF->m_style, m_previousMSDF->m_msdfBaseSize);
			}
		}
	}

	bool DrawableTextDrawing::cache(const ResolvedGlyph& glyph)
	{
		// 主書体のみで描ける場合、フォールバック登録数によらず配列の確保は不要。
		if (m_fallbacks.size() < glyph.fontIndex)
		{
			const auto& fallbacks = m_primary.data->getFallbackFonts();
			if (fallbacks.size() < glyph.fontIndex)
			{
				return false;
			}
			m_fallbacks.resize(fallbacks.size());
		}

		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		if (not face.atlas)
		{
			if (glyph.fontIndex)
			{
				face.data = m_primary.data->getFallbackFonts()[glyph.fontIndex - 1].data;
			}
			face.atlas = &face.data->getGlyphCache();
		}
		return face.atlas->cache(*face.data, glyph.glyphIndex, Horizontal);
	}

	void DrawableTextDrawing::prepareFace(Face& face)
	{
		// エフェクト内で同じ書体のアトラスが拡張されても、今回の UV と対になる画像を使う。
		auto& region = face.region.emplace(face.atlas->getTexture());
		face.invSize = Vec2{ (1.0 / region.size.x), (1.0 / region.size.y) };
		const auto& info = face.data->getInfo();
		face.scale = (m_size / info.baseSize);
		face.height = (info.height() * face.scale);
		face.ascender = (info.ascender * face.scale);
		face.snap = ((info.renderingMethod == FontMethod::Bitmap) && (m_size == info.baseSize));
		face.color = info.properties.hasColor;
		face.verticalCOLRv1 = ((m_direction == ReadingDirection::TopToBottom) && info.properties.isCOLRv1);
		const auto custom = (face.color ? TextStyle::Type::CustomColorFontShader : TextStyle::Type::CustomTextFontShader);
		if (m_style.type != custom)
		{
			face.shader = &SIV3D_ENGINE(Font)->getFontShader(info.renderingMethod, m_style.type);
		}
		if ((info.renderingMethod == FontMethod::MSDF) && (not face.color) && (m_style.type != TextStyle::Type::Default))
		{
			face.msdfBaseSize = info.baseSize;
		}
	}

	bool DrawableTextDrawing::upload()
	{
		const auto prepare = [this](Face& face)
		{
			if (not face.atlas)
			{
				return true;
			}
			if (not face.atlas->updateTexture())
			{
				return false;
			}

			prepareFace(face);
			return true;
		};

		if (not prepare(m_primary))
		{
			return false;
		}
		for (auto& face : m_fallbacks)
		{
			if (not prepare(face))
			{
				return false;
			}
		}
		return true;
	}

	void DrawableTextDrawing::draw(const ResolvedGlyph& glyph, const int32 index, const Vec2 origin, const double baselineY)
	{
		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		const double top = (baselineY - face.ascender);
		drawGlyph(face, glyph.glyphIndex, index, glyph.source(), origin, top, (top + face.height));
	}

	void DrawableTextDrawing::drawRun(const std::span<const TextLineGlyph> glyphs, const size_t first, const Vec2 baseline)
	{
		m_primary.atlas = &m_primary.data->getGlyphCache();
		prepareFace(m_primary);
		const double top = (baseline.y - m_primary.ascender);
		for (size_t i = 0; i < glyphs.size(); ++i)
		{
			const auto& glyph = glyphs[i];
			drawGlyph(m_primary, glyph.glyphIndex, static_cast<int32>(first + i), glyph.source,
				(baseline + glyph.pen + glyph.offset), top, (top + m_primary.height));
		}
	}

	void DrawableTextDrawing::drawVertical(const ResolvedGlyph& glyph, const int32 index, const Vec2 origin,
		const double top, const double bottom)
	{
		auto& face = (glyph.fontIndex ? m_fallbacks[glyph.fontIndex - 1] : m_primary);
		drawGlyph(face, glyph.glyphIndex, index, glyph.source(), origin, top, bottom);
	}

	void DrawableTextDrawing::drawGlyph(Face& face, const GlyphIndex glyphIndex, const int32 index, const TextRange source,
		Vec2 origin, const double top, const double bottom)
	{
		if (face.shader != m_activeShader)
		{
			if (face.shader)
			{
				m_shader.emplace(*face.shader);
			}
			else
			{
				m_shader.reset(); // 呼び出し側のカスタムシェーダに戻す
			}
			m_activeShader = face.shader;
		}
		if (face.msdfBaseSize && (face.msdfBaseSize != m_msdfBaseSize))
		{
			if (not m_msdfBaseSize)
			{
				m_previousMSDF = ActiveMSDFDrawing;
				ActiveMSDFDrawing = this;
			}
			m_msdfBaseSize = face.msdfBaseSize;
			Graphics2D::SetMSDFParameters(m_style, m_msdfBaseSize);
		}

		const auto& cached = face.atlas->get(glyphIndex, Horizontal);
		auto& region = *face.region;
		region.uvRect = GlyphUV(cached, face.invSize);
		region.size = Float2{ (cached.textureRegionWidth * face.scale), (cached.textureRegionHeight * face.scale) };
		// Noto COLRv1 は縦原点の Y が 0。Skia の画像を送りの中央に置き、明示された位置補正は保つ。
		if (face.verticalCOLRv1 && (origin.y == top) && (top < bottom))
		{
			origin.y += ((bottom - top) * 0.5 + (cached.info.top - cached.info.height * 0.5) * face.scale);
		}
		const Vec2 pos = GlyphPosition(cached, origin, face.scale, face.snap);
		// 空白のように画像が空の字形もエフェクトに渡す。
		m_effect.draw(region, GlyphContext{
			.pos = pos,
			.index = index,
			.totalGlyphCount = m_totalGlyphCount,
			.top = top,
			.bottom = bottom,
			.readingDirection = m_direction,
			.isColorGlyph = face.color,
			.isEllipsis = (source.begin == source.end),
			.source = source });
	}

	bool CFont::prepareTextRuns(const std::span<const TextLineRun> runs, const std::span<const TextLineGlyph> glyphs)
	{
		auto& fonts = m_runFonts;
		fonts.clear();
		fonts.reserve(runs.size());
		const Font* currentFont = nullptr;
		FontData* data = nullptr;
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
			auto& atlas = data->getGlyphCache();
			fonts.push_back({ &info, &atlas });
			for (const auto& glyph : VisibleGlyphs(glyphs, run))
			{
				if (not atlas.cache(*data, glyph.glyphIndex, Horizontal))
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

		return true;
	}

	bool CFont::drawStyledText(const TextLayout& layout, const Vec2 pos, const TextStyle& style, const ITextEffect& effect)
	{
		const auto& runs = layout.runs();
		const auto& glyphs = layout.glyphs();
		if (not prepareTextRuns(runs, glyphs))
		{
			return false;
		}

		// エフェクトから別の段落を描くと m_runFonts が更新される。各区間の書体は保持した配置から取得する。
		for (const auto& line : layout.lines())
		{
			const Vec2 baseline = (pos + line.baseline);
			for (const auto& run : runs.subspan(line.firstRun, line.runCount))
			{
				if (not run.glyphCount)
				{
					continue;
				}
				DrawableTextDrawing drawing{ *m_fonts[run.font.id()], style, run.size, effect, Horizontal, static_cast<int32>(glyphs.size()) };
				drawing.drawRun(glyphs.subspan(run.firstGlyph, run.glyphCount), run.firstGlyph, baseline);
			}
		}
		return true;
	}

	bool CFont::drawTextLines(const std::span<const TextLineRun> allRuns, const std::span<const TextLineGlyph> glyphs,
		const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color, const PixelShader* msdfShader)
	{
		// Print は画面に残った行だけを渡す。区間と字形の添字は元の段落のまま参照する。
		const size_t firstRun = (lines.empty() ? 0 : lines.front().firstRun);
		const auto runs = allRuns.subspan(firstRun);
		if (not prepareTextRuns(runs, glyphs))
		{
			return false;
		}

		Optional<ScopedCustomShader2D> shader;
		const PixelShader* active = nullptr;
		Vec2 baseline = pos;
		size_t nextLine = 0;
		for (size_t i = 0; i < runs.size(); ++i)
		{
			// 空行が続く場合は同じ firstRun の最後の行が描画対象。
			while ((nextLine < lines.size()) && (lines[nextLine].firstRun == (firstRun + i)))
			{
				baseline = (pos + lines[nextLine++].baseline);
			}
			const auto& run = runs[i];
			const auto& font = m_runFonts[i];
			if ((not font.info) && (not run.icon))
			{
				continue;
			}

			const FontMethod method = (font.info ? font.info->renderingMethod : FontMethod::Bitmap);
			const auto& ps = ((msdfShader && (method == FontMethod::MSDF)) ? *msdfShader
				: m_shader->getFontShader(method, TextStyle::Type::Default));
			if (active != &ps)
			{
				shader.emplace(ps);
				active = &ps;
			}

			// RGB は区間の指定を優先し、描画時のアルファで本文と強調部分を一緒にフェードする。
			const ColorF runColor = (run.color ? ColorF{ *run.color, (run.color->a * color.a) } : color);
			if (run.icon)
			{
				run.icon.drawBase(run.size, (baseline + run.pen), runColor);
			}
			else
			{
				DrawGlyphs(*font.info, *font.atlas, VisibleGlyphs(glyphs, run), baseline, run.size, runColor);
			}
		}

		return true;
	}
}
