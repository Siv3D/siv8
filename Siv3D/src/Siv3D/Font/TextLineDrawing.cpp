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
# include <Siv3D/ScopeExit.hpp>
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

		// エフェクトから別の DrawableText を描く場合、シェーダの復元だけでは外側の定数は戻らない。
		thread_local const TextShaderState* ActiveMSDFDrawing = nullptr;

		// 文字送りでは末尾の区間の途中までが渡される。準備と描画に同じ字形列を使う。
		[[nodiscard]]
		std::span<const TextLineGlyph> VisibleGlyphs(const std::span<const TextLineGlyph> glyphs, const TextLineRun& run)
		{
			return glyphs.subspan(run.firstGlyph, Min(run.glyphCount, (glyphs.size() - run.firstGlyph)));
		}

		[[nodiscard]]
		ColorF RunColor(const TextLineRun& run, const ColorF& color) noexcept
		{
			return (run.color ? ColorF{ *run.color, (run.color->a * color.a) } : color);
		}

		enum class DecorationLayer : uint8
		{
			Background,
			Underline,
			Strikethrough,
		};

		[[nodiscard]]
		ColorF DecorationColor(const DecorationLayer layer, const TextLineRun& run, const ColorF& color) noexcept
		{
			if (layer == DecorationLayer::Background)
			{
				const Color bg = run.backgroundColor;
				return ColorF{ bg, ((bg.a / 255.0) * color.a) };
			}

			const auto& line = ((layer == DecorationLayer::Underline) ? run.underline : run.strikethrough);
			return line.resolve(RunColor(run, color), color.a);
		}

		// 隣接区間を行ごとにまとめ、半透明の装飾にも継ぎ目を作らない。
		void DrawDecorations(const DecorationLayer layer, const std::span<const TextLineRun> runs,
			const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color, const bool vertical,
			const double visibleEnd)
		{
			auto* renderer = SIV3D_ENGINE(Renderer2D);
			const auto axis = (vertical ? &Vec2::y : &Vec2::x);
			for (const auto& line : lines)
			{
				if (runs.size() <= line.firstRun)
				{
					break;
				}

				const Vec2 baseline = (pos + line.baseline);
				const size_t end = Min((line.firstRun + line.runCount), runs.size());
				for (size_t i = line.firstRun; i < end;)
				{
					const auto& run = runs[i++];
					const ColorF fill = DecorationColor(layer, run, color);
					if (fill.a == 0)
					{
						continue;
					}
					while ((i < end) && ((layer != DecorationLayer::Strikethrough) || (runs[i].size == run.size))
						&& (DecorationColor(layer, runs[i], color) == fill))
					{
						++i;
					}

					const double begin = (baseline.*axis + run.pen.*axis);
					const auto& last = runs[i - 1];
					const double stop = (baseline.*axis + ((i == runs.size()) ? visibleEnd : (last.pen.*axis + last.advance.*axis)));
					if (stop <= begin)
					{
						continue;
					}

					double low = (vertical ? (baseline.x - line.descender) : (baseline.y - line.ascender));
					double high = (vertical ? (baseline.x + line.ascender) : (baseline.y + line.descender));
					if (layer != DecorationLayer::Background)
					{
						// 下線は行の寸法から決め、混植や文字送りで動かさない。取り消し線は各区間の文字の中央を通す。
						const bool underline = (layer == DecorationLayer::Underline);
						const double size = (underline ? (line.ascender * (vertical ? 1.5 : 1.0)) : run.size);
						const double half = Max(0.5, (size * 0.04));
						const double center = (vertical
							? (baseline.x + (underline ? (line.ascender * 0.87) : 0.0))
							: (baseline.y + (underline ? (size * 0.14) : (-size * 0.35))));
						low = (center - half);
						high = (center + half);
					}
					const FloatRect rect = (vertical ? FloatRect{ low, begin, high, stop } : FloatRect{ begin, low, stop, high });
					renderer->addRect(rect, fill.toFloat4());
				}
			}
		}

		// 結合記号も同じ上下端を使う。次のクラスタのペン位置には字間が入るので、末尾の字形の送りから下端を求める。
		void VisitVerticalGlyphs(const std::span<const TextLineGlyph> glyphs, const double y, const auto& draw)
		{
			for (size_t i = 0; i < glyphs.size();)
			{
				const size_t first = i++;
				while ((i < glyphs.size()) && (glyphs[i].source == glyphs[first].source))
				{
					++i;
				}
				const auto& last = glyphs[i - 1];
				const double top = (y + glyphs[first].pen.y);
				const double bottom = (y + (last.pen.y + last.advance.y));
				for (size_t j = first; j < i; ++j)
				{
					draw(j, top, bottom);
				}
			}
		}

		// Noto COLRv1 は縦原点の Y が 0。グリフ画像を送りの中央に置き、明示された位置補正は保つ。
		[[nodiscard]]
		Vec2 VerticalColorOrigin(const GlyphCache& cached, Vec2 origin, const double scale, const double top, const double bottom)
		{
			if ((origin.y == top) && (top < bottom))
			{
				origin.y += ((bottom - top) * 0.5 + (cached.info.top - cached.info.height * 0.5) * scale);
			}
			return origin;
		}

		void DrawGlyphs(const FontFaceInfo& info, const GlyphCacheManager& atlas, const std::span<const TextLineGlyph> glyphs,
			const Vec2 baseline, const double size, const ColorF& color, const bool vertical)
		{
			const double scale = (size / info.baseSize);
			const bool snap = ((info.renderingMethod == FontMethod::Bitmap) && (size == info.baseSize));
			const Float4 diffuse = (info.properties.hasColor ? ColorF{ 1.0, color.a } : color).toFloat4();
			const Texture& texture = atlas.getTexture();
			const Size atlasSize = texture.size();
			const Vec2 invSize{ (1.0 / atlasSize.x), (1.0 / atlasSize.y) };
			auto* renderer = SIV3D_ENGINE(Renderer2D);

			const auto draw = [&](const GlyphCache& cached, const Vec2 origin)
			{
				const int32 w = cached.textureRegionWidth;
				const int32 h = cached.textureRegionHeight;
				if ((w == 0) || (h == 0))
				{
					return;
				}

				const Vec2 pos = GlyphPosition(cached, origin, scale, snap);
				renderer->addTexturedQuad(texture, FloatQuad::FromRect(pos.x, pos.y, (w * scale), (h * scale)), cached.uvRect(invSize), diffuse);
			};

			if (vertical && info.properties.isCOLRv1)
			{
				VisitVerticalGlyphs(glyphs, baseline.y, [&](const size_t i, const double top, const double bottom)
				{
					const auto& glyph = glyphs[i];
					const auto& cached = atlas.get(glyph.glyphIndex, Horizontal);
					draw(cached, VerticalColorOrigin(cached, (baseline + glyph.pen + glyph.offset), scale, top, bottom));
				});
				return;
			}
			for (const auto& glyph : glyphs)
			{
				draw(atlas.get(glyph.glyphIndex, Horizontal), (baseline + glyph.pen + glyph.offset));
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

	TextShaderState::~TextShaderState()
	{
		reset();
	}

	GlyphShader TextShaderState::Select(const FontFaceInfo& info, const TextStyle& style)
	{
		GlyphShader shader;
		const auto custom = (info.properties.hasColor ? TextStyle::Type::CustomColorFontShader : TextStyle::Type::CustomTextFontShader);
		if (style.type != custom)
		{
			shader.ps = &SIV3D_ENGINE(Font)->getFontShader(info.renderingMethod, style.type);
		}
		if ((info.renderingMethod == FontMethod::MSDF) && (not info.properties.hasColor) && (style.type != TextStyle::Type::Default))
		{
			shader.msdfBaseSize = info.baseSize;
		}
		return shader;
	}

	void TextShaderState::bind(const GlyphShader shader, const TextStyle& style)
	{
		if (shader.ps != m_activeShader)
		{
			if (shader.ps)
			{
				m_shader.emplace(*shader.ps);
			}
			else
			{
				m_shader.reset(); // 呼び出し側のカスタムシェーダに戻す
			}
			m_activeShader = shader.ps;
		}
		// 同じ書体・シェーダーでも区間ごとに輪郭色や影が変わる。指定は描画中のラベルまたは区間が保持する。
		if (shader.msdfBaseSize && ((shader.msdfBaseSize != m_msdfBaseSize) || (m_msdfStyle != &style)))
		{
			if (not m_msdfStyle)
			{
				m_previousMSDF = ActiveMSDFDrawing;
				ActiveMSDFDrawing = this;
			}
			m_msdfStyle = &style;
			m_msdfBaseSize = shader.msdfBaseSize;
			Graphics2D::SetMSDFParameters(style, m_msdfBaseSize);
		}
	}

	void TextShaderState::reset()
	{
		m_shader.reset();
		m_activeShader = nullptr;
		if (m_msdfStyle)
		{
			ActiveMSDFDrawing = m_previousMSDF;
			m_msdfStyle = nullptr;
			if (m_previousMSDF)
			{
				Graphics2D::SetMSDFParameters(*m_previousMSDF->m_msdfStyle, m_previousMSDF->m_msdfBaseSize);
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
		face.shader = TextShaderState::Select(info, m_style);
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
		const auto draw = [&](const size_t i, const double top, const double bottom)
		{
			const auto& glyph = glyphs[i];
			drawGlyph(m_primary, glyph.glyphIndex, static_cast<int32>(first + i), glyph.source,
				(baseline + glyph.pen + glyph.offset), top, bottom);
		};
		if (m_direction == ReadingDirection::TopToBottom)
		{
			VisitVerticalGlyphs(glyphs, baseline.y, draw);
			return;
		}

		const double top = (baseline.y - m_primary.ascender);
		for (size_t i = 0; i < glyphs.size(); ++i)
		{
			draw(i, top, (top + m_primary.height));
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
		m_shaders.bind(face.shader, m_style);

		const auto& cached = face.atlas->get(glyphIndex, Horizontal);
		auto& region = *face.region;
		region.uvRect = cached.uvRect(face.invSize);
		region.size = Float2{ (cached.textureRegionWidth * face.scale), (cached.textureRegionHeight * face.scale) };
		if (face.verticalCOLRv1)
		{
			origin = VerticalColorOrigin(cached, origin, face.scale, top, bottom);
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
		DecorationLayers layers;
		return prepareTextRuns(runs, glyphs, layers);
	}

	bool CFont::prepareTextRuns(const std::span<const TextLineRun> runs, const std::span<const TextLineGlyph> glyphs, DecorationLayers& layers)
	{
		auto& fonts = m_runFonts;
		fonts.clear();
		fonts.reserve(runs.size());
		const Font* currentFont = nullptr;
		FontData* data = nullptr;
		// 同じ書体が離れた区間にも現れる。全区間の字形を揃えてからアトラスを転送する。
		for (const auto& run : runs)
		{
			layers.background |= (run.backgroundColor.a != 0);
			layers.underline |= static_cast<bool>(run.underline);
			layers.strikethrough |= static_cast<bool>(run.strikethrough);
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
		const auto direction = layout.readingDirection();
		for (const auto& line : layout.lines())
		{
			const Vec2 baseline = (pos + line.baseline);
			for (const auto& run : runs.subspan(line.firstRun, line.runCount))
			{
				if (not run.glyphCount)
				{
					continue;
				}
				DrawableTextDrawing drawing{ *m_fonts[run.font.id()], style, run.size, effect, direction, static_cast<int32>(glyphs.size()) };
				drawing.drawRun(glyphs.subspan(run.firstGlyph, run.glyphCount), run.firstGlyph, baseline);
			}
		}
		return true;
	}

	bool CFont::drawTextLines(const std::span<const TextLineRun> allRuns, const std::span<const TextLineGlyph> allGlyphs,
		const std::span<const TextLayoutLine> lines, const Vec2 pos, const ColorF& color, const TextLineDrawOptions& options)
	{
		// Print は画面に残った行だけを渡す。区間と字形の添字は元の段落のまま参照する。
		const size_t firstRun = (lines.empty() ? 0 : lines.front().firstRun);
		const auto runs = allRuns.subspan(firstRun);
		const auto glyphs = allGlyphs.first(Min(options.visibleGlyphCount, allGlyphs.size()));
		DecorationLayers layers;
		if (not prepareTextRuns(runs, glyphs, layers))
		{
			return false;
		}

		const bool vertical = (options.direction == ReadingDirection::TopToBottom);
		Optional<PixelShader> previousPS;
		const ScopeExit restore{ [&]
		{
			if (previousPS)
			{
				Graphics2D::Internal::SetCustomPixelShader(previousPS);
			}
		} };
		double visibleEnd = 0;
		if (layers.background || layers.underline || layers.strikethrough)
		{
			// 背景と線は標準の図形シェーダーを使う。
			previousPS = Graphics2D::GetCustomPixelShader();
			if (previousPS)
			{
				Graphics2D::Internal::SetCustomPixelShader(none);
			}
			// 最後の区間内で止まるときは、縦書きでも字間を含む次のクラスタの位置まで塗る。
			const auto& last = runs.back();
			const auto end = ((glyphs.size() < (last.firstGlyph + last.glyphCount))
				? allGlyphs[glyphs.size()].pen : (last.pen + last.advance));
			visibleEnd = (vertical ? end.y : end.x);
			if (layers.background)
			{
				DrawDecorations(DecorationLayer::Background, allRuns, lines, pos, color, vertical, visibleEnd);
			}
		}

		static constexpr TextStyle DefaultStyle{};
		const auto& baseStyle = (options.style ? *options.style : DefaultStyle);
		TextShaderState shaders;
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

			const auto& style = (run.textStyle ? *run.textStyle : baseStyle);
			GlyphShader shader;
			if (font.info && (style.type != TextStyle::Type::Default))
			{
				shader = TextShaderState::Select(*font.info, style);
				// 装飾用に解除していた呼び出し側のシェーダーは、指定した種類の文字だけに適用する。
				if ((not shader.ps) && previousPS)
				{
					shader.ps = &*previousPS;
				}
			}
			else
			{
				const FontMethod method = (font.info ? font.info->renderingMethod : FontMethod::Bitmap);
				shader.ps = ((options.msdfShader && (method == FontMethod::MSDF)) ? options.msdfShader
					: &m_shader->getFontShader(method, TextStyle::Type::Default));
			}
			shaders.bind(shader, style);

			// RGB は区間の指定を優先し、描画時のアルファで本文と強調部分を一緒にフェードする。
			const ColorF runColor = RunColor(run, color);
			if (run.icon)
			{
				Vec2 origin = (baseline + run.pen);
				if (vertical)
				{
					// 字間を除いた送りの中央に、横書き用のベースライン設定によらず置く。
					origin.y += (run.icon.verticalAdvance(run.size) * 0.5);
					origin -= run.icon.regionBase(run.size).center();
				}
				run.icon.drawBase(run.size, origin, runColor);
			}
			else
			{
				DrawGlyphs(*font.info, *font.atlas, VisibleGlyphs(glyphs, run), baseline, run.size, runColor, vertical);
			}
		}

		shaders.reset();
		if (layers.underline)
		{
			DrawDecorations(DecorationLayer::Underline, allRuns, lines, pos, color, vertical, visibleEnd);
		}
		if (layers.strikethrough)
		{
			DrawDecorations(DecorationLayer::Strikethrough, allRuns, lines, pos, color, vertical, visibleEnd);
		}
		return true;
	}
}
